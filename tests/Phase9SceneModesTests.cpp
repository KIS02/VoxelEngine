#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>

#include "assets/AssetManager.h"
#include "render/frame/FrameBuilder.h"
#include "scene/demo/DemoScene.h"
#include "scene/object/SceneObject.h"
#include "ui/InventoryHud.h"
#include "ui/UIManager.h"


namespace
{
    void require( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }

    std::size_t expectedDrawCount( const ve::DemoScene& scene ) {
        std::size_t count = 1;
        scene.chunkMeshes().forEachMaterialMesh(
            [&]( const ve::ChunkPosition&, ve::BlockMaterialKey, const ve::MeshData&,
                 std::uint64_t, std::uint64_t ) {
                ++count;
            }
        );
        return count;
    }

    void requireCubeDraw( const ve::DemoScene& scene, const ve::AssetManager& assets,
                          const ve::RenderFrame& frame ) {
        std::size_t cubeObjectCount = 0;
        const ve::MaterialData* expectedMaterial = nullptr;
        scene.objects().forEach([&]( const ve::SceneObject& object ) {
            if (object.meshAssetId != scene.cubeMeshId())
                return;

            require(object.materialAssetId != 0, "Cube SceneObject must have a Material");
            expectedMaterial = &assets.material(object.materialAssetId);
            ++cubeObjectCount;
        });
        require(cubeObjectCount == 1, "Demo Scene must own one Cube with a stable Mesh ID");

        std::size_t cubeDrawCount = 0;
        for (const ve::RenderDraw& draw : frame.draws) {
            if (draw.meshId != scene.cubeMeshId())
                continue;

            require(draw.mesh == &scene.cubeMesh(), "Cube Draw must use the SceneObject Mesh");
            require(draw.material == expectedMaterial, "Cube Draw must use the SceneObject Material");
            ++cubeDrawCount;
        }
        require(cubeDrawCount == 1, "Demo Cube must be submitted exactly once");
    }

    void testFixedScene() {
        ve::AssetManager assets{};
        ve::DemoScene scene(assets);
        ve::UIManager ui{};

        require(scene.world().chunkCount() == 4, "Fixed demo must have four Chunks");
        require(scene.world().dirtyChunkCount() == 0, "Fixed demo must start clean");

        const ve::RenderFrame frame = ve::FrameBuilder::build(
            scene, assets, ui, 800, 600, false, ve::RenderBackend::Software
        );
        require(frame.draws.size() == expectedDrawCount(scene),
                "Fixed demo must submit each Material Submesh and one Cube");
        require(!frame.sky.lut, "Fixed benchmark demo must keep its original sky cost");
        requireCubeDraw(scene, assets, frame);

        scene.gameplay().inventory().set(1, ve::ItemStack{ ve::ItemId::Torch, 1 });
        ve::InputActions equip{};
        equip.hotbarNumber = 1;
        scene.camera().setPosition(ve::Vec3{ 8.0f, 7.0f, 6.0f });
        scene.update(0.0f, false, {}, equip);
        const auto litFrame = ve::FrameBuilder::build(scene, assets, ui, 800, 600, true, ve::RenderBackend::OpenGL);
        const auto torch = std::find_if(litFrame.lighting.sceneLights.begin(), litFrame.lighting.sceneLights.end(),
            []( const ve::SceneLightData& light ) { return light.type == ve::LightType::Point && light.range == 12.0f; });
        require(torch != litFrame.lighting.sceneLights.end() && torch->position.x == 8.0f &&
                torch->position.y == 7.0f && torch->position.z == 6.0f, "Selected torch lights the player's position");
        const auto torchId = torch->objectId;
        equip.hotbarNumber = 0;
        scene.update(0.0f, false, {}, equip);
        const auto unlitFrame = ve::FrameBuilder::build(scene, assets, ui, 800, 600, true, ve::RenderBackend::Software);
        require(std::none_of(unlitFrame.lighting.sceneLights.begin(), unlitFrame.lighting.sceneLights.end(),
            [&]( const ve::SceneLightData& light ) { return light.objectId == torchId; }),
            "Changing slots turns the torch off");

        std::cout << "[PASS] Fixed demo contract\n";
    }

    void testInventoryClosePaths() {
        ve::AssetManager assets{};
        ve::DemoScene scene(assets);
        auto& gameplay = scene.gameplay();
        auto& inventory = gameplay.inventory();
        auto& grid = gameplay.crafting();

        const auto openAndCarry = [&] {
            for (std::size_t i = 0; i < inventory.size(); ++i)
                inventory.set(i, std::nullopt);
            inventory.set(8, ve::ItemStack{ ve::ItemId::Dirt, 2 });
            scene.update(0.0f, false, {}, ve::InputActions{ .toggleInventory = true });
            grid.setWorkbench(true);
            grid.slots().set(0, ve::ItemStack{ ve::ItemId::Grass, 3 });
            const auto slot = ve::InventoryLayout::create(800, 600, 3)->inventorySlot(8);
            scene.update(0.0f, false, {}, ve::InputActions{
                .cursorX = slot.x, .cursorY = slot.y, .inventoryLeft = true,
                .renderWidth = 800, .renderHeight = 600
            });
            require(scene.inventoryOpen() && !inventory.at(8), "Fixture must leave a stack on the cursor");
        };
        const auto requireReturned = [&]( ve::ItemId first, ve::ItemId second ) {
            require(!scene.inventoryOpen() && grid.width() == 2 && !grid.slots().at(0) &&
                    inventory.at(0) && inventory.at(1) &&
                    inventory.at(0)->id == first && inventory.at(1)->id == second &&
                    inventory.at(0)->count + inventory.at(1)->count == 5 &&
                    !inventory.at(2) && gameplay.worldItems().all().empty(),
                    "Closing must return cursor and ingredients once and reset the workbench");
        };

        openAndCarry();
        scene.update(0.0f, false, {}, ve::InputActions{ .closeInventory = true });
        requireReturned(ve::ItemId::Dirt, ve::ItemId::Grass);

        openAndCarry();
        gameplay.player().alive = false;
        gameplay.player().health = 0.0f;
        scene.update(0.0f, false, {}, {});
        requireReturned(ve::ItemId::Dirt, ve::ItemId::Grass);

        gameplay.player().alive = true;
        gameplay.player().health = gameplay.player().stats.maxHealth;
        openAndCarry();
        require(scene.saveForExit(), "Save exit should close and return the items");
        requireReturned(ve::ItemId::Grass, ve::ItemId::Dirt);
        std::cout << "[PASS] Inventory close, death, and save return cursor and ingredients\n";
    }

    void testProceduralScene() {
        ve::AssetManager assets{};
        ve::DemoScene scene(assets, ve::DemoTerrainMode::Procedural, 1234);
        ve::UIManager ui{};

        require(scene.world().chunkCount() == 9, "Procedural demo must have nine Chunks");
        require(scene.world().dirtyChunkCount() == 0, "Procedural demo must start clean");

        const ve::RenderFrame software = ve::FrameBuilder::build(
            scene, assets, ui, 800, 600, true, ve::RenderBackend::Software
        );
        const ve::RenderFrame opengl = ve::FrameBuilder::build(
            scene, assets, ui, 800, 600, true, ve::RenderBackend::OpenGL
        );

        require(software.draws.size() == expectedDrawCount(scene),
                "Procedural demo must submit each Material Submesh and one Cube");
        require(opengl.draws.size() == software.draws.size(),
                "OpenGL and Software must submit the same number of Draws");
        require(software.sky.lut && software.sky.lut == opengl.sky.lut,
                "Both renderers must use the same procedural sky");
        const auto sun = std::find_if(software.lighting.sceneLights.begin(), software.lighting.sceneLights.end(),
            []( const ve::SceneLightData& light ) { return light.type == ve::LightType::Directional; });
        require(sun != software.lighting.sceneLights.end() &&
                ve::dot(sun->directionToLight, software.sky.lut->sunDirection) > 0.9999f,
                "Sky must use the same sun direction as terrain lighting");
        const auto& transmission = software.sky.lut->sunTransmittance;
        require(std::abs(sun->color.r * sun->intensity - transmission.r) < 1.0e-5f &&
                std::abs(sun->color.g * sun->intensity - transmission.g) < 1.0e-5f &&
                std::abs(sun->color.b * sun->intensity - transmission.b) < 1.0e-5f,
                "Terrain sunlight must use the sky LUT's atmospheric transmission");
        requireCubeDraw(scene, assets, software);
        requireCubeDraw(scene, assets, opengl);

        std::cout << "[PASS] Procedural demo draw contract\n";
    }
}


int main() {
    try {
        testFixedScene();
        testInventoryClosePaths();
        testProceduralScene();

        std::cout << "All Phase9 Scene mode unit tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
