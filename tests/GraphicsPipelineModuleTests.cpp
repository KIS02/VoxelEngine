#include <cassert>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "assets/mesh/MeshData.h"
#include "assets/texture/Texture2D.h"
#include "modules/ModuleManager.h"
#include "modules/graphics_pipeline/GraphicsPipelineVisualizer.h"
#include "modules/graphics_pipeline/PipelineStartupPolicy.h"


namespace
{
    void check( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }

    ve::RenderFrame makeScene( const ve::MeshData& mesh, const ve::MaterialData& material ) {
        ve::RenderFrame frame{};
        frame.projection = ve::Mat4::scale(ve::Vec3{ 0.04f, 0.04f, 0.04f });
        frame.draws.push_back(ve::RenderDraw{ &mesh, ve::Mat4::identity(), 1, 1234, &material });
        frame.voxelDrawCount = 1;
        frame.ui.crosshair.enabled = true;
        frame.selectionOutline.enabled = true;
        return frame;
    }

    void testStartupPolicy() {
        namespace fs = std::filesystem;
        const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path directory = fs::temp_directory_path() / ("ve_pipeline_policy_" + std::to_string(ticks));
        fs::create_directories(directory);
        const std::uint64_t seed = 87;
        check(ve::PipelineStartupPolicy::shouldAutoStart(directory, seed, true, true), "Fresh world should start");
        check(!ve::PipelineStartupPolicy::shouldAutoStart(directory, seed, true, false), "Disabled auto-start");
        check(!ve::PipelineStartupPolicy::shouldAutoStart(directory, seed, false, true), "Fixed demo must not auto-start");

        const std::vector<std::string> paths{
            "world_87.vew", "inventory_87.vei", "player_87.vep", "oriented_87.vbo", "time_87.vet"
        };
        for (const std::string& filename : paths) {
            const fs::path file = directory / filename;
            std::ofstream(file.string()) << "test";
            check(ve::PipelineStartupPolicy::hasExistingSave(directory, seed), "Existing save not detected");
            check(!ve::PipelineStartupPolicy::shouldAutoStart(directory, seed, true, true),
                  "Auto-start must not run on existing world");
            check(ve::PipelineStartupPolicy::shouldAutoStart(directory, seed + 1, true, true),
                  "Different seed must not be blocked");
            fs::remove(file);
        }
        fs::remove_all(directory);
    }

    void testSharedLocalOriginAndWorldPositions( const ve::MaterialData& material ) {
        using namespace ve;
        MeshData mesh(
            std::vector<Vertex>{
                Vertex{ Vec3{ 1.0f, 1.0f, 1.0f } },
                Vertex{ Vec3{ 3.0f, 1.0f, 1.0f } },
                Vertex{ Vec3{ 1.0f, 3.0f, 1.0f } }
            },
            std::vector<std::uint32_t>{ 0, 1, 2 }
        );
        const auto make_frame = [&mesh, &material]() {
            RenderFrame frame{};
            frame.projection = Mat4::scale(Vec3{ 0.04f, 0.04f, 0.04f });
            frame.draws.push_back(RenderDraw{ &mesh, Mat4::identity(), 1, 401, &material });
            frame.draws.push_back(RenderDraw{ &mesh, Mat4::translation(Vec3{ 16.0f, 0.0f, 0.0f }),
                                              1, 402, &material });
            frame.voxelDrawCount = 2;
            return frame;
        };

        GraphicsPipelineSettings settings{};
        settings.transformSeconds = 0.25f;
        GraphicsPipelineVisualizer visualizer(settings);
        visualizer.start();

        RenderFrame local_frame = make_frame();
        visualizer.processFrame(local_frame, 800, 600);
        check(visualizer.capturedChunkCount() == 2, "Both visible chunks must be captured");
        check(local_frame.ui.screenTriangles.size() == 6 * 8,
              "Two distinct world chunks must retain all local vertex markers");
        for (std::size_t vertex = 0; vertex < 3; vertex++) {
            const Vec2& first = local_frame.ui.screenTriangles[vertex * 8].a;
            const Vec2& second = local_frame.ui.screenTriangles[(vertex + 3) * 8].a;
            check(std::abs(first.x - second.x) < 0.001f &&
                  std::abs(first.y - second.y) < 0.001f,
                  "Equal local coordinates must overlap at Local stage independent of Chunk position");
        }
        // All local vertices must be centered around the screen midpoint,
        // never around a projected per-Chunk anchor.
        const Vec2& local_point = local_frame.ui.screenTriangles[0].a;
        check(std::abs(local_point.x - 400.0f) < 150.0f &&
              std::abs(local_point.y - 300.0f) < 150.0f,
              "Local presentation must start near the common screen center");

        visualizer.update(settings.transformSeconds);
        check(visualizer.stage() == PipelineStage::WorldToView,
              "World stage should follow Local-to-World interpolation");
        RenderFrame world_frame = make_frame();
        visualizer.processFrame(world_frame, 800, 600);
        for (std::size_t vertex = 0; vertex < 3; vertex++) {
            const Vec2& first = world_frame.ui.screenTriangles[vertex * 8].a;
            const Vec2& second = world_frame.ui.screenTriangles[(vertex + 3) * 8].a;
            check(second.x - first.x > 50.0f,
                  "World positions must preserve actual displacement between Chunks");
            check(std::abs(second.y - first.y) < 0.001f,
                  "Pure X translation must not introduce an artificial World Y displacement");
        }

        visualizer.interrupt();
        RenderFrame raster_frame = make_frame();
        visualizer.processFrame(raster_frame, 800, 600);
        check(!raster_frame.ui.screenTriangles.empty(),
              "Rasterization must preserve projected wireframe and vertex overlays");
        bool found_projected_marker = false;
        for (const ScreenOverlayTriangle& triangle : raster_frame.ui.screenTriangles) {
            if (triangle.color != makeColor(255, 213, 110)) {
                continue;
            }
            // The final viewport coordinates must use the true MVP result,
            // not the temporary presentation scale used in earlier stages.
            check(std::abs(triangle.a.x - 416.0f) < 0.01f &&
                  std::abs(triangle.a.y - 288.0f) < 0.01f,
                  "Rasterized vertex must retain its exact projected position");
            found_projected_marker = true;
            break;
        }
        check(found_projected_marker, "Rasterization must retain projected circular markers");
    }

    void testAllVisibleChunks( const ve::MeshData& mesh, const ve::MaterialData& material ) {
        using namespace ve;
        RenderFrame frame{};
        frame.projection = Mat4::scale(Vec3{ 0.04f, 0.04f, 0.04f });
        frame.draws.push_back(RenderDraw{ &mesh, Mat4::identity(), 1, 101, &material });
        frame.draws.push_back(RenderDraw{ &mesh, Mat4::identity(), 1, 102, &material }); // Same Chunk, other material.
        frame.draws.push_back(RenderDraw{ &mesh, Mat4::translation(Vec3{ 16.0f, 0.0f, 0.0f }), 1, 103, &material });
        frame.draws.push_back(RenderDraw{ &mesh, Mat4::translation(Vec3{ 320.0f, 0.0f, 0.0f }), 1, 104, &material });
        frame.voxelDrawCount = 4;
        frame.draws.push_back(RenderDraw{ &mesh, Mat4::translation(Vec3{ 0.0f, 0.0f, 0.0f }), 1, 105, &material });
        GraphicsPipelineSettings settings{};
        settings.maxTriangles = 2;
        settings.wireThicknessPixels = 1.0f;
        settings.pointSizePixels = 6.0f;
        GraphicsPipelineVisualizer visualizer(settings);
        visualizer.start();
        visualizer.processFrame(frame, 800, 600);
        check(visualizer.capturedChunkCount() == 2, "Must capture both visible chunks, not distant or Scene draws");
        check(frame.draws.size() == 1, "Vertex stage must output only its wire mesh");
        check(frame.voxelDrawCount == 0, "Vertex stage must not expose original Chunk draws");
        check(frame.ui.screenTriangles.size() >= 8, "Circular vertex markers must be screen overlays");
        check(frame.ui.screenTriangles.size() % 8 == 0, "Every vertex marker must have eight fan triangles");
        const ve::Vec2 center = frame.ui.screenTriangles[0].a;
        const float expected_radius = settings.pointSizePixels * 0.5f;
        for (std::size_t index = 0; index < 8; index++) {
            const ve::ScreenOverlayTriangle& triangle = frame.ui.screenTriangles[index];
            check(std::abs(triangle.a.x - center.x) < 0.0001f &&
                  std::abs(triangle.a.y - center.y) < 0.0001f,
                  "All circle sectors must share one center");
            const float dx = triangle.b.x - center.x;
            const float dy = triangle.b.y - center.y;
            check(std::abs(dx * dx + dy * dy - expected_radius * expected_radius) < 0.01f,
                  "Circle sectors must match the configured point radius");
        }
        const ve::Vec2 diagonal = frame.ui.screenTriangles[1].b;
        check(diagonal.x > center.x && diagonal.y > center.y,
              "Circle markers must contain diagonal boundary points, not square corners");

        visualizer.interrupt();
        RenderFrame raster = makeScene(mesh, material);
        visualizer.processFrame(raster, 800, 600);
        check(!raster.ui.screenTriangles.empty(), "Raster stage must preserve wireframe above fragments");
        std::size_t round_marker_triangles = 0;
        for (const ve::ScreenOverlayTriangle& triangle : raster.ui.screenTriangles) {
            if (triangle.color == ve::makeColor(255, 213, 110)) {
                ++round_marker_triangles;
            }
        }
        check(round_marker_triangles >= 8 && round_marker_triangles % 8 == 0,
              "Raster overlay must preserve the same circular vertex markers");
        check(raster.ui.screenRects.size() == 2, "Raster reveal should start fully masked");
        check(raster.draws[0].meshId == 1234, "Raster stage must restore original game geometry");
        visualizer.interrupt();
        RenderFrame completed = makeScene(mesh, material);
        visualizer.processFrame(completed, 800, 600);
        check(completed.ui.screenTriangles.empty(), "FinalFrame must remove wireframe");
        check(completed.ui.screenRects.empty(), "FinalFrame must remove raster mask");
    }
}


int main() {
    using namespace ve;
    MeshData mesh(
        std::vector<Vertex>{
            Vertex{ Vec3{ -0.6f, -0.4f, 0.0f } },
            Vertex{ Vec3{ 0.6f, -0.4f, 0.0f } },
            Vertex{ Vec3{ 0.0f, 0.5f, 0.0f } }
        },
        std::vector<std::uint32_t>{ 0, 1, 2 }
    );
    Texture2D texture(1, 1);
    texture.setPixel(0, 0, makeColor(255, 255, 255));
    MaterialData material{};
    material.texture = &texture;

    testStartupPolicy();
    testSharedLocalOriginAndWorldPositions(material);
    testAllVisibleChunks(mesh, material);

    check(GraphicsPipelineSettings{}.pointSizePixels == 4.0f,
          "Default vertex marker diameter must be 4 pixels");
    GraphicsPipelineSettings settings{};
    settings.transformSeconds = 0.2f;
    settings.rasterSeconds = 0.4f;
    auto visualizer = std::make_unique<GraphicsPipelineVisualizer>(settings);
    GraphicsPipelineVisualizer* module = visualizer.get();
    ModuleManager manager{};
    check(manager.registerModule("pipeline", std::move(visualizer)), "Registration failed");
    check(!manager.registerModule("pipeline", std::make_unique<GraphicsPipelineVisualizer>(settings)),
          "Duplicate registered");
    check(manager.enabled("pipeline"), "Registered module disabled");
    check(manager.start("pipeline"), "Start failed");
    check(manager.pausesScene(), "Scene must pause before capture");

    for (int step = 0; step < 4; ++step) {
        RenderFrame frame = makeScene(mesh, material);
        manager.processFrame(frame, 800, 600);
        check(frame.draws.size() == 1, "Interpolation must render wire mesh separately from point overlays");
        check(!frame.ui.screenTriangles.empty(), "Vertex markers must be visible above the wire mesh");
        check(frame.draws.front().meshId != 1234, "Original Gameplay mesh leaked");
        check(!frame.ui.crosshair.enabled, "Gameplay HUD should be hidden");
        check(!frame.selectionOutline.enabled, "Selection outline should be hidden");
        check(module->stage() == static_cast<PipelineStage>(step + 1), "Unexpected transform stage");
        manager.update(0.2f);
    }

    check(module->stage() == PipelineStage::Rasterization, "Raster phase missing");
    RenderFrame raster = makeScene(mesh, material);
    manager.processFrame(raster, 800, 600);
    check(raster.draws.front().meshId == 1234, "Raster must render the real Scene");
    check(raster.ui.screenRects.size() == 2, "First raster frame must hide whole Scene");
    check(raster.ui.screenRects[0].width == 800, "First raster row not masked");
    check(raster.ui.screenRects[1].height == 599, "Remaining rows not masked");
    check(!raster.ui.screenTriangles.empty(), "Raster must preserve wireframe on top of mask");

    manager.update(0.2f);
    raster = makeScene(mesh, material);
    manager.processFrame(raster, 800, 600);
    check(raster.ui.screenRects.size() == 2, "Half-scan mask should cover lower rows");
    check(raster.ui.screenRects[0].y == 300, "Half-scan row should be 300");
    check(raster.ui.screenRects[1].y == 301, "Remaining rows should start at 301");
    check(!raster.ui.screenTriangles.empty(), "Wireframe must remain during partial reveal");

    manager.update(0.2f);
    check(module->stage() == PipelineStage::FinalFrame, "FinalFrame must precede resume");
    check(manager.pausesScene(), "Scene must remain paused during FinalFrame");
    RenderFrame finalFrame = makeScene(mesh, material);
    manager.processFrame(finalFrame, 800, 600);
    check(finalFrame.draws.front().meshId == 1234, "FinalFrame must retain original draws");
    check(finalFrame.ui.screenRects.empty(), "FinalFrame must not contain mask");
    check(finalFrame.ui.screenTriangles.empty(), "FinalFrame must remove wireframe");
    manager.update(0.001f);
    check(!manager.pausesScene(), "Gameplay must resume after final frame");

    check(manager.setEnabled("pipeline", false), "Disabling failed");
    check(!manager.start("pipeline"), "Disabled module started");
    check(manager.setEnabled("pipeline", true), "Re-enabling failed");
    check(manager.start("pipeline"), "Re-start failed");
    RenderFrame restarted = makeScene(mesh, material);
    manager.processFrame(restarted, 800, 600);
    check(module->stage() == PipelineStage::LocalToWorld, "Restart capture failed");
    module->setKeyboardInterrupt(false);
    check(!module->interrupt(), "Interrupt must respect setting");
    module->setKeyboardInterrupt(true);
    check(module->interrupt(), "Interrupt should advance to rasterization");
    check(module->stage() == PipelineStage::Rasterization, "Interrupt exposed Scene too early");
    RenderFrame skipped = makeScene(mesh, material);
    manager.processFrame(skipped, 800, 600);
    check(skipped.ui.screenRects.size() == 2, "Skipped transform must begin with an opaque mask");
    check(!skipped.ui.screenTriangles.empty(), "Skipped transform must keep raster wireframe");
    check(module->interrupt(), "Second interrupt should finish rasterization");
    check(module->stage() == PipelineStage::FinalFrame, "FinalFrame must precede resume after skip");
    manager.update(0.01f);
    check(!manager.anyRunning(), "Skipped module did not finish");

    ModuleManager inputManager{};
    auto inputVisualizer = std::make_unique<GraphicsPipelineVisualizer>(settings);
    GraphicsPipelineVisualizer* inputModule = inputVisualizer.get();
    check(inputManager.registerModule("graphics_pipeline", std::move(inputVisualizer)),
          "Input test registration failed");
    ModuleInput keys{};
    keys.set(Key::F4, true);
    inputManager.processInput(keys);
    check(inputManager.anyRunning(), "F4 should start module through generic input routing");
    inputManager.processInput(keys);
    check(inputModule->stage() == PipelineStage::Waiting, "Held F4 must not double trigger");
    keys.set(Key::F4, false);
    inputManager.processInput(keys);
    keys.set(Key::F5, true);
    inputManager.processInput(keys);
    check(!inputModule->settings().showModuleUi, "F5 must toggle module-local UI");
    keys.set(Key::F5, false);
    inputManager.processInput(keys);
    keys.set(Key::F6, true);
    inputManager.processInput(keys);
    check(inputModule->settings().showGameplayUi, "F6 must toggle gameplay HUD");
    keys.set(Key::F6, false);
    inputManager.processInput(keys);
    keys.set(Key::F7, true);
    inputManager.processInput(keys);
    check(!inputModule->settings().keyboardInterrupt, "F7 must toggle keyboard interruption");
    keys.set(Key::F7, false);
    inputManager.processInput(keys);
    keys.set(Key::F4, true);
    inputManager.processInput(keys);
    check(inputModule->stage() == PipelineStage::Waiting, "F4 interruption must respect F7 setting");
    keys.set(Key::F4, false);
    inputManager.processInput(keys);
    keys.set(Key::F7, true);
    inputManager.processInput(keys);
    check(inputModule->settings().keyboardInterrupt, "F7 must restore interruption");
    keys.set(Key::F4, true);
    inputManager.processInput(keys);
    check(inputModule->stage() == PipelineStage::Waiting, "Held F4 must not advance without release");
    keys.set(Key::F4, false);
    inputManager.processInput(keys);
    keys.set(Key::F4, true);
    inputManager.processInput(keys);
    check(inputModule->stage() == PipelineStage::Waiting, "Skipping before capture must keep waiting");
    RenderFrame inputFrame = makeScene(mesh, material);
    inputManager.processFrame(inputFrame, 800, 600);
    check(inputModule->stage() == PipelineStage::Rasterization,
          "Skipping transforms must begin rasterization after capture");
    check(inputFrame.ui.screenRects.size() == 2,
          "Skipping transforms must not expose gameplay until rasterization begins");

    std::cout << "[PASS] GraphicsPipelineModuleTests\n";
}
