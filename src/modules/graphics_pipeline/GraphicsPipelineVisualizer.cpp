#include "modules/graphics_pipeline/GraphicsPipelineVisualizer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>

#include "assets/mesh/Vertex.h"
#include "math/Vec4.h"
#include "render/frame/RenderFrame.h"
#include "voxel/chunk/Chunk.h"


namespace ve
{
    namespace
    {
        constexpr std::uint64_t VisualizationMeshId = std::numeric_limits<std::uint64_t>::max() - 16;
        constexpr std::size_t GlobalTriangleLimit = 12000;
        const Color32 WireColor = makeColor(120, 225, 255);
        const Color32 PointColor = makeColor(255, 213, 110);
        constexpr int POINT_CIRCLE_SEGMENTS = 8;
        constexpr float DIAGONAL = 0.70710678118f;
        constexpr std::array<Vec2, POINT_CIRCLE_SEGMENTS> CIRCLE_DIRECTIONS = {
            Vec2{ 1.0f, 0.0f }, Vec2{ DIAGONAL, DIAGONAL },
            Vec2{ 0.0f, 1.0f }, Vec2{ -DIAGONAL, DIAGONAL },
            Vec2{ -1.0f, 0.0f }, Vec2{ -DIAGONAL, -DIAGONAL },
            Vec2{ 0.0f, -1.0f }, Vec2{ DIAGONAL, -DIAGONAL }
        };

        bool finite( const Vec2& p ) {
            return std::isfinite(p.x) && std::isfinite(p.y);
        }

        struct PlanarBounds {
            Vec2 minimum{};
            Vec2 maximum{};
            bool initialized = false;

            void include( const Vec2& position ) {
                if (!finite(position)) {
                    return;
                }
                if (!initialized) {
                    minimum = position;
                    maximum = position;
                    initialized = true;
                    return;
                }
                minimum.x = std::min(minimum.x, position.x);
                minimum.y = std::min(minimum.y, position.y);
                maximum.x = std::max(maximum.x, position.x);
                maximum.y = std::max(maximum.y, position.y);
            }

            Vec2 center() const {
                return Vec2{ minimum.x * 0.5f + maximum.x * 0.5f,
                             minimum.y * 0.5f + maximum.y * 0.5f };
            }
        };

        struct CapturedTransform {
            Vec3 local{};
            Vec4 world{};
            Vec4 view{};
            Vec4 clip{};
        };

        // Share one display transform across every visible Chunk. This preserves
        // inter-Chunk displacement rather than anchoring each Chunk separately.
        float pixelsPerUnit( const PlanarBounds& bounds, const Vec2& origin, int width, int height ) {
            if (!bounds.initialized) {
                return 1.0f;
            }
            const float EXTENT_X = std::max(std::abs(bounds.minimum.x - origin.x),
                                            std::abs(bounds.maximum.x - origin.x));
            const float EXTENT_Y = std::max(std::abs(bounds.minimum.y - origin.y),
                                            std::abs(bounds.maximum.y - origin.y));
            const float X_SCALE = static_cast<float>(width) * 0.41f / std::max(EXTENT_X, 0.01f);
            const float Y_SCALE = static_cast<float>(height) * 0.41f / std::max(EXTENT_Y, 0.01f);
            return std::min(X_SCALE, Y_SCALE);
        }

        Vec2 displayPosition( const Vec2& position, const Vec2& origin, float scale, int width, int height ) {
            return Vec2{ (position.x - origin.x) * scale * 2.0f / static_cast<float>(width),
                         (position.y - origin.y) * scale * 2.0f / static_cast<float>(height) };
        }

        Vec2 lerp( const Vec2& a, const Vec2& b, float t ) {
            return Vec2{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
        }

        void appendQuad( std::vector<Vertex>& vertices, std::vector<std::uint32_t>& indices,
                         const Vec2& a, const Vec2& b, float halfThickness, Color32 color ) {
            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            const float length = std::sqrt(dx * dx + dy * dy);
            if (length < 0.00001f || !std::isfinite(length))
                return;

            const Vec2 offset{ -dy * halfThickness / length, dx * halfThickness / length };
            const std::array<Vec2, 4> corners{
                Vec2{ a.x + offset.x, a.y + offset.y }, Vec2{ a.x - offset.x, a.y - offset.y },
                Vec2{ b.x - offset.x, b.y - offset.y }, Vec2{ b.x + offset.x, b.y + offset.y }
            };
            const std::uint32_t base = static_cast<std::uint32_t>(vertices.size());
            for (const Vec2& p : corners)
                vertices.push_back(Vertex{ Vec3{ p.x, p.y, 0.0f }, color, Vec2{}, Vec3{ 0.0f, 0.0f, 1.0f } });

            indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
        }

        void appendScreenQuad( std::vector<ScreenOverlayTriangle>& triangles,
                               const std::array<Vec2, 4>& p, Color32 color ) {
            triangles.push_back(ScreenOverlayTriangle{ p[0], p[1], p[2], color });
            triangles.push_back(ScreenOverlayTriangle{ p[0], p[2], p[3], color });
        }

        // Screen-space filled circle. The same triangles work in both render backends.
        void appendScreenCircle( std::vector<ScreenOverlayTriangle>& triangles,
                                 const Vec2& center, float radius, Color32 color ) {
            for (int i = 0; i < POINT_CIRCLE_SEGMENTS; i++) {
                const Vec2& first = CIRCLE_DIRECTIONS[static_cast<std::size_t>(i)];
                const Vec2& second = CIRCLE_DIRECTIONS[static_cast<std::size_t>((i + 1) % POINT_CIRCLE_SEGMENTS)];
                triangles.push_back(ScreenOverlayTriangle{
                    center,
                    Vec2{ center.x + first.x * radius, center.y + first.y * radius },
                    Vec2{ center.x + second.x * radius, center.y + second.y * radius },
                    color
                });
            }
        }

        bool clipLine( Vec2& a, Vec2& b, int width, int height ) {
            const Vec2 start = a;
            const Vec2 end = b;
            const float dx = end.x - start.x;
            const float dy = end.y - start.y;
            float lower = 0.0f;
            float upper = 1.0f;
            const std::array<float, 4> p{ -dx, dx, -dy, dy };
            const std::array<float, 4> q{ start.x, static_cast<float>(width) - start.x,
                                           start.y, static_cast<float>(height) - start.y };
            for (std::size_t i = 0; i < p.size(); ++i) {
                if (std::abs(p[i]) < 1e-8f) {
                    if (q[i] < 0.0f)
                        return false;
                } else {
                    const float t = q[i] / p[i];
                    if (p[i] < 0.0f)
                        lower = std::max(lower, t);
                    else
                        upper = std::min(upper, t);
                    if (lower > upper)
                        return false;
                }
            }
            a = lerp(start, end, lower);
            b = lerp(start, end, upper);
            return true;
        }

        Vec2 screenPosition( const Vec2& ndc, int width, int height ) {
            return Vec2{ (ndc.x + 1.0f) * static_cast<float>(width) * 0.5f,
                         (1.0f - ndc.y) * static_cast<float>(height) * 0.5f };
        }

        bool intersectsFrustum( const Mat4& mvp ) {
            std::array<Vec4, 8> corners{};
            int index = 0;
            for (int x : { 0, Chunk::Size }) {
                for (int y : { 0, Chunk::Size }) {
                    for (int z : { 0, Chunk::Size })
                        corners[static_cast<std::size_t>(index++)] = mvp * Vec4{ Vec3{
                            static_cast<float>(x), static_cast<float>(y), static_cast<float>(z) }, 1.0f };
                }
            }
            // Homogeneous six-plane rejection: reject only if the entire Chunk box is outside.
            for (int plane = 0; plane < 6; ++plane) {
                bool completelyOutside = true;
                for (const Vec4& p : corners) {
                    float distance = 0.0f;
                    switch (plane) {
                        case 0: distance = p.w + p.x; break;
                        case 1: distance = p.w - p.x; break;
                        case 2: distance = p.w + p.y; break;
                        case 3: distance = p.w - p.y; break;
                        case 4: distance = p.w + p.z; break;
                        default: distance = p.w - p.z; break;
                    }
                    if (distance >= 0.0f) {
                        completelyOutside = false;
                        break;
                    }
                }
                if (completelyOutside)
                    return false;
            }
            return true;
        }

        const char* label( PipelineStage stage ) {
            switch (stage) {
                case PipelineStage::Waiting: return "WAITING FOR MESH";
                case PipelineStage::LocalToWorld: return "LOCAL -> WORLD";
                case PipelineStage::WorldToView: return "WORLD -> VIEW";
                case PipelineStage::ViewToProjection: return "VIEW -> PROJECTION";
                case PipelineStage::ProjectionToViewport: return "PERSPECTIVE -> VIEWPORT";
                case PipelineStage::Rasterization: return "RASTERIZATION";
                case PipelineStage::FinalFrame: return "GAMEPLAY READY";
                case PipelineStage::Stopped: return "STOPPED";
            }
            return "UNKNOWN";
        }
    }


    GraphicsPipelineVisualizer::GraphicsPipelineVisualizer( GraphicsPipelineSettings settings )
        : settings_(settings) {
        if (!(settings_.transformSeconds > 0.0f) || !std::isfinite(settings_.transformSeconds) ||
            !(settings_.rasterSeconds > 0.0f) || !std::isfinite(settings_.rasterSeconds) ||
            !(settings_.wireThicknessPixels > 0.0f) || !std::isfinite(settings_.wireThicknessPixels) ||
            !(settings_.pointSizePixels > 0.0f) || !std::isfinite(settings_.pointSizePixels) ||
            settings_.maxTriangles <= 0)
            throw std::invalid_argument("Invalid graphics pipeline visualization settings");

        whiteTexture_.setPixel(0, 0, WireColor);
        wireMaterial_.texture = &whiteTexture_;
        wireMaterial_.specularStrength = 0.0f;
    }

    ModuleCommand GraphicsPipelineVisualizer::processInput( const ModuleInput& input ) {
        const bool f4 = input.down(Key::F4);
        const bool f5 = input.down(Key::F5);
        const bool f6 = input.down(Key::F6);
        const bool f7 = input.down(Key::F7);

        if (f5 && !previousF5_)
            setShowModuleUi(!settings_.showModuleUi);
        if (f6 && !previousF6_)
            setShowGameplayUi(!settings_.showGameplayUi);
        if (f7 && !previousF7_)
            setKeyboardInterrupt(!settings_.keyboardInterrupt);

        ModuleCommand command = ModuleCommand::None;
        if (f4 && !previousF4_) {
            if (running()) {
                if (interrupt())
                    std::cout << "[Module] Pipeline stage skipped\n";
            } else {
                command = ModuleCommand::Start;
            }
        }

        previousF4_ = f4;
        previousF5_ = f5;
        previousF6_ = f6;
        previousF7_ = f7;
        return command;
    }

    void GraphicsPipelineVisualizer::start() {
        vertices_.clear();
        edgeIndices_.clear();
        pointIndices_.clear();
        rasterWireOverlay_.clear();
        vertexPointOverlay_.clear();
        wireMesh_.reset();
        capturedWidth_ = 0;
        capturedHeight_ = 0;
        capturedChunkCount_ = 0;
        lastWireStage_ = PipelineStage::Stopped;
        lastWireProgressStep_ = -1;
        elapsed_ = 0.0f;
        skipTransforms_ = false;
        stage_ = PipelineStage::Waiting;
    }

    void GraphicsPipelineVisualizer::stop() {
        stage_ = PipelineStage::Stopped;
        skipTransforms_ = false;
        elapsed_ = 0.0f;
        vertices_.clear();
        edgeIndices_.clear();
        pointIndices_.clear();
        rasterWireOverlay_.clear();
        vertexPointOverlay_.clear();
        wireMesh_.reset();
    }

    bool GraphicsPipelineVisualizer::running() const {
        return stage_ != PipelineStage::Stopped;
    }

    bool GraphicsPipelineVisualizer::pausesScene() const {
        return running();
    }

    PipelineStage GraphicsPipelineVisualizer::stage() const {
        return stage_;
    }

    float GraphicsPipelineVisualizer::clamp01( float value ) {
        return std::clamp(value, 0.0f, 1.0f);
    }

    float GraphicsPipelineVisualizer::stageProgress() const {
        if (stage_ == PipelineStage::FinalFrame)
            return 1.0f;
        if (stage_ == PipelineStage::Waiting || stage_ == PipelineStage::Stopped)
            return 0.0f;
        const float duration = stage_ == PipelineStage::Rasterization
            ? settings_.rasterSeconds : settings_.transformSeconds;
        return clamp01(elapsed_ / duration);
    }

    std::size_t GraphicsPipelineVisualizer::capturedChunkCount() const {
        return capturedChunkCount_;
    }

    const GraphicsPipelineSettings& GraphicsPipelineVisualizer::settings() const {
        return settings_;
    }

    void GraphicsPipelineVisualizer::setShowModuleUi( bool enabled ) {
        settings_.showModuleUi = enabled;
    }

    void GraphicsPipelineVisualizer::setShowGameplayUi( bool enabled ) {
        settings_.showGameplayUi = enabled;
    }

    void GraphicsPipelineVisualizer::setKeyboardInterrupt( bool enabled ) {
        settings_.keyboardInterrupt = enabled;
    }

    bool GraphicsPipelineVisualizer::interrupt() {
        if (!settings_.keyboardInterrupt || !running())
            return false;

        if (stage_ == PipelineStage::Waiting)
            skipTransforms_ = true;
        else if (stage_ >= PipelineStage::LocalToWorld && stage_ <= PipelineStage::ProjectionToViewport) {
            stage_ = PipelineStage::Rasterization;
            elapsed_ = 0.0f;
        } else if (stage_ == PipelineStage::Rasterization) {
            stage_ = PipelineStage::FinalFrame;
            elapsed_ = 0.0f;
        }
        return true;
    }

    void GraphicsPipelineVisualizer::update( float deltaTime ) {
        if (!running() || stage_ == PipelineStage::Waiting)
            return;
        if (!std::isfinite(deltaTime) || deltaTime < 0.0f)
            throw std::invalid_argument("Invalid visualization delta time");

        if (stage_ == PipelineStage::FinalFrame) {
            stop();
            return;
        }

        elapsed_ += deltaTime;
        while (stage_ != PipelineStage::FinalFrame) {
            const float duration = stage_ == PipelineStage::Rasterization
                ? settings_.rasterSeconds : settings_.transformSeconds;
            if (elapsed_ < duration)
                break;

            elapsed_ -= duration;
            if (stage_ == PipelineStage::Rasterization) {
                stage_ = PipelineStage::FinalFrame;
                elapsed_ = 0.0f;
            } else {
                stage_ = static_cast<PipelineStage>(static_cast<int>(stage_) + 1);
            }
        }
    }

    bool GraphicsPipelineVisualizer::capture( const RenderFrame& frame, int width, int height ) {
        using ChunkKey = std::tuple<int, int, int>;
        std::map<ChunkKey, std::vector<const RenderDraw*>> groups;
        const std::size_t voxelDrawCount = std::min(frame.voxelDrawCount, frame.draws.size());

        for (std::size_t i = 0; i < voxelDrawCount; ++i) {
            const RenderDraw& draw = frame.draws[i];
            if (!draw.mesh || draw.mesh->indices().empty())
                continue;
            const Vec4 origin = draw.model * Vec4{ Vec3{}, 1.0f };
            const ChunkKey key{ static_cast<int>(std::lround(origin.x / Chunk::Size)),
                                static_cast<int>(std::lround(origin.y / Chunk::Size)),
                                static_cast<int>(std::lround(origin.z / Chunk::Size)) };
            groups[key].push_back(&draw);
        }

        std::vector<std::vector<const RenderDraw*>> visible;
        for (const auto& [key, draws] : groups) {
            if (intersectsFrustum(frame.projection * frame.view * draws.front()->model))
                visible.push_back(draws);
        }
        if (visible.empty())
            return false;

        // Every visible Chunk receives its own triangle budget, including all material submeshes.
        // The overall safety cap prevents pathological Geometry uploads with large view distances.
        const std::size_t perChunkBudget = std::min(static_cast<std::size_t>(settings_.maxTriangles),
            std::max(std::size_t{ 1 }, GlobalTriangleLimit / visible.size()));
        std::vector<AnimatedVertex> captured;
        std::vector<std::uint32_t> edges;
        std::vector<std::uint32_t> points;
        std::set<std::tuple<long long, long long, long long>> uniquePoints;
        std::vector<CapturedTransform> transforms;
        PlanarBounds world_bounds{};
        PlanarBounds view_bounds{};
        PlanarBounds clip_bounds{};
        captured.reserve(visible.size() * std::min(perChunkBudget, std::size_t{ 256 }) * 3);
        transforms.reserve(captured.capacity());

        for (const auto& group : visible) {
            std::size_t triangleTotal = 0;
            for (const RenderDraw* draw : group)
                triangleTotal += draw->mesh->triangleCount();
            if (triangleTotal == 0)
                continue;

            std::size_t used = 0;
            for (const RenderDraw* draw : group) {
                const auto& meshVertices = draw->mesh->vertices();
                const auto& meshIndices = draw->mesh->indices();
                const std::size_t count = draw->mesh->triangleCount();
                if (count == 0)
                    continue;
                const std::size_t proportional = std::max(std::size_t{ 1 },
                    perChunkBudget * count / triangleTotal);
                const std::size_t limit = std::min(count, std::min(proportional, perChunkBudget - used));
                for (std::size_t triangle = 0; triangle < limit; ++triangle) {
                    const std::size_t sourceTriangle = triangle * count / limit;
                    for (int corner = 0; corner < 3; ++corner) {
                        const std::uint32_t sourceIndex = meshIndices[sourceTriangle * 3 + corner];
                        if (sourceIndex >= meshVertices.size())
                            throw std::logic_error("Chunk mesh index out of range");
                        const Vec3& local = meshVertices[sourceIndex].position;
                        const Vec4 world = draw->model * Vec4{ local, 1.0f };
                        const Vec4 view = frame.view * world;
                        const Vec4 clip = frame.projection * view;

                        // Preserve the actual transformation results. Only the
                        // presentation coordinates are normalized after capture.
                        world_bounds.include(Vec2{ world.x, world.y });
                        view_bounds.include(Vec2{ view.x, view.y });
                        clip_bounds.include(Vec2{ clip.x, clip.y });
                        transforms.push_back(CapturedTransform{ local, world, view, clip });
                        AnimatedVertex vertex{};
                        vertex.visible = clip.w > 0.001f && std::isfinite(clip.w);
                        captured.push_back(vertex);
                        const std::uint32_t index = static_cast<std::uint32_t>(captured.size() - 1);
                        edges.push_back(index);
                        const auto pointKey = std::make_tuple(std::llround(world.x * 256.0f),
                            std::llround(world.y * 256.0f), std::llround(world.z * 256.0f));
                        if (uniquePoints.insert(pointKey).second)
                            points.push_back(index);
                    }
                }
                used += limit;
                if (used >= perChunkBudget)
                    break;
            }
        }
        if (edges.empty()) {
            return false;
        }

        // Local coordinates use one origin at the screen center for every
        // Chunk. World coordinates use one shared origin and one shared scale.
        // View and Clip stages use the camera origin, while the last stage
        // uses exact NDC values from perspective division.
        const float LOCAL_SCALE = static_cast<float>(std::min(width, height)) * 0.45f /
                                  static_cast<float>(Chunk::Size);
        const Vec2 WORLD_ORIGIN = world_bounds.center();
        const float WORLD_SCALE = pixelsPerUnit(world_bounds, WORLD_ORIGIN, width, height);
        const Vec2 CAMERA_ORIGIN{};
        const float VIEW_SCALE = pixelsPerUnit(view_bounds, CAMERA_ORIGIN, width, height);
        const float CLIP_SCALE = pixelsPerUnit(clip_bounds, CAMERA_ORIGIN, width, height);
        const Vec2 CHUNK_LOCAL_CENTER{ Chunk::Size * 0.5f, Chunk::Size * 0.5f };
        for (std::size_t i = 0; i < captured.size(); i++) {
            const CapturedTransform& transform = transforms[i];
            AnimatedVertex& vertex = captured[i];
            vertex.positions[0] = displayPosition(Vec2{ transform.local.x, transform.local.y },
                                                   CHUNK_LOCAL_CENTER, LOCAL_SCALE, width, height);
            vertex.positions[1] = displayPosition(Vec2{ transform.world.x, transform.world.y },
                                                   WORLD_ORIGIN, WORLD_SCALE, width, height);
            vertex.positions[2] = displayPosition(Vec2{ transform.view.x, transform.view.y },
                                                   CAMERA_ORIGIN, VIEW_SCALE, width, height);
            vertex.positions[3] = displayPosition(Vec2{ transform.clip.x, transform.clip.y },
                                                   CAMERA_ORIGIN, CLIP_SCALE, width, height);
            vertex.positions[4] = vertex.visible
                ? Vec2{ transform.clip.x / transform.clip.w, transform.clip.y / transform.clip.w }
                : vertex.positions[3];
        }

        vertices_ = std::move(captured);
        edgeIndices_ = std::move(edges);
        pointIndices_ = std::move(points);
        capturedChunkCount_ = visible.size();
        capturedWidth_ = width;
        capturedHeight_ = height;
        wireMesh_.reset();
        vertexPointOverlay_.clear();
        lastWireStage_ = PipelineStage::Stopped;
        buildRasterWireOverlay(width, height);
        return true;
    }

    void GraphicsPipelineVisualizer::buildWireMesh( int width, int height ) {
        const int step = static_cast<int>(stage_) - static_cast<int>(PipelineStage::LocalToWorld);
        const int steps = std::max(1, static_cast<int>(std::ceil(settings_.transformSeconds * 30.0f)));
        const int progressStep = std::clamp(static_cast<int>(stageProgress() * steps), 0, steps);
        if (wireMesh_ && stage_ == lastWireStage_ && progressStep == lastWireProgressStep_)
            return;

        lastWireStage_ = stage_;
        lastWireProgressStep_ = progressStep;
        const float progress = static_cast<float>(progressStep) / static_cast<float>(steps);
        const float halfThickness = settings_.wireThicknessPixels / static_cast<float>(height);
        std::vector<Vertex> vertices;
        std::vector<std::uint32_t> indices;
        vertices.reserve(edgeIndices_.size() * 8);
        indices.reserve(edgeIndices_.size() * 12);

        for (std::size_t i = 0; i + 2 < edgeIndices_.size(); i += 3) {
            const std::array<std::uint32_t, 3> triangle{ edgeIndices_[i], edgeIndices_[i + 1], edgeIndices_[i + 2] };
            for (int edge = 0; edge < 3; ++edge) {
                const AnimatedVertex& a = vertices_[triangle[edge]];
                const AnimatedVertex& b = vertices_[triangle[(edge + 1) % 3]];
                if (step == 3 && (!a.visible || !b.visible))
                    continue;
                const Vec2 p = lerp(a.positions[step], a.positions[step + 1], progress);
                const Vec2 q = lerp(b.positions[step], b.positions[step + 1], progress);
                if (finite(p) && finite(q))
                    appendQuad(vertices, indices, p, q, halfThickness, WireColor);
            }
        }

        wireMesh_ = std::make_unique<MeshData>(std::move(vertices), std::move(indices));
        // Draw vertex markers in the generic screen overlay pass so they remain visible
        // above the wire mesh, independently of lighting and depth testing.
        vertexPointOverlay_.clear();
        vertexPointOverlay_.reserve(pointIndices_.size() * POINT_CIRCLE_SEGMENTS);
        const float point_radius = settings_.pointSizePixels * 0.5f;
        for (std::uint32_t index : pointIndices_) {
            const AnimatedVertex& vertex = vertices_[index];
            if (step == 3 && !vertex.visible) {
                continue;
            }
            const Vec2 ndc = lerp(vertex.positions[step], vertex.positions[step + 1], progress);
            if (!finite(ndc)) {
                continue;
            }
            const Vec2 position = screenPosition(ndc, width, height);
            if (position.x < -point_radius || position.y < -point_radius ||
                position.x > static_cast<float>(width) + point_radius ||
                position.y > static_cast<float>(height) + point_radius) {
                continue;
            }
            appendScreenCircle(vertexPointOverlay_, position, point_radius, PointColor);
        }
        ++meshRevision_;
    }

    void GraphicsPipelineVisualizer::buildRasterWireOverlay( int width, int height ) {
        rasterWireOverlay_.clear();
        rasterWireOverlay_.reserve(edgeIndices_.size() * 2 + pointIndices_.size() * POINT_CIRCLE_SEGMENTS);
        const float halfThickness = settings_.wireThicknessPixels * 0.5f;
        const float halfPoint = settings_.pointSizePixels * 0.5f;

        for (std::size_t i = 0; i + 2 < edgeIndices_.size(); i += 3) {
            const std::array<std::uint32_t, 3> triangle{ edgeIndices_[i], edgeIndices_[i + 1], edgeIndices_[i + 2] };
            for (int edge = 0; edge < 3; ++edge) {
                const AnimatedVertex& from = vertices_[triangle[edge]];
                const AnimatedVertex& to = vertices_[triangle[(edge + 1) % 3]];
                if (!from.visible || !to.visible || !finite(from.positions[4]) || !finite(to.positions[4]))
                    continue;
                Vec2 a = screenPosition(from.positions[4], width, height);
                Vec2 b = screenPosition(to.positions[4], width, height);
                if (!clipLine(a, b, width, height))
                    continue;
                const Vec2 d{ b.x - a.x, b.y - a.y };
                const float length = std::sqrt(d.x * d.x + d.y * d.y);
                if (length < 0.0001f)
                    continue;
                const Vec2 n{ -d.y * halfThickness / length, d.x * halfThickness / length };
                appendScreenQuad(rasterWireOverlay_, {
                    Vec2{ a.x + n.x, a.y + n.y }, Vec2{ a.x - n.x, a.y - n.y },
                    Vec2{ b.x - n.x, b.y - n.y }, Vec2{ b.x + n.x, b.y + n.y }
                }, WireColor);
            }
        }

        for (std::uint32_t index : pointIndices_) {
            const AnimatedVertex& vertex = vertices_[index];
            if (!vertex.visible || !finite(vertex.positions[4]))
                continue;
            const Vec2 p = screenPosition(vertex.positions[4], width, height);
            if (p.x < 0.0f || p.y < 0.0f || p.x >= width || p.y >= height)
                continue;
            appendScreenCircle(rasterWireOverlay_, p, halfPoint, PointColor);
        }
    }

    void GraphicsPipelineVisualizer::appendModuleUi( RenderFrame& frame ) const {
        if (!settings_.showModuleUi)
            return;
        DebugOverlaySettings overlay{};
        overlay.enabled = true;
        overlay.originX = 12;
        overlay.originY = 12;
        overlay.lines = {
            "GRAPHICS PIPELINE VISUALIZER", label(stage_),
            "CHUNKS " + std::to_string(capturedChunkCount_),
            "PROGRESS " + std::to_string(static_cast<int>(stageProgress() * 100.0f)) + "%",
            "F4 SKIP | F5 UI | F6 HUD | F7 INTERRUPT"
        };
        frame.ui.additionalDebugOverlays.push_back(std::move(overlay));
    }

    void GraphicsPipelineVisualizer::applyRasterReveal( RenderFrame& frame, int width, int height ) const {
        const std::uint64_t total = static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
        const std::uint64_t visible = static_cast<std::uint64_t>(static_cast<double>(total) * stageProgress());
        const int completeRows = static_cast<int>(visible / static_cast<std::uint64_t>(width));
        const int partial = static_cast<int>(visible % static_cast<std::uint64_t>(width));
        const Color32 black = makeColor(5, 12, 24);

        if (completeRows < height && partial < width)
            frame.ui.screenRects.push_back(ScreenFillRect{ partial, completeRows, width - partial, 1, black });
        if (completeRows + 1 < height)
            frame.ui.screenRects.push_back(ScreenFillRect{ 0, completeRows + 1, width, height - completeRows - 1, black });
    }

    void GraphicsPipelineVisualizer::processFrame( RenderFrame& frame, int width, int height ) {
        if (!running() || width <= 0 || height <= 0)
            return;

        if (stage_ == PipelineStage::Waiting) {
            if (!capture(frame, width, height)) {
                frame.draws.clear();
                frame.voxelDrawCount = 0;
                frame.ui = UIFrameData{};
                frame.selectionOutline.enabled = false;
                frame.clearColor = makeColor(5, 12, 24);
                appendModuleUi(frame);
                return;
            }
            stage_ = skipTransforms_ ? PipelineStage::Rasterization : PipelineStage::LocalToWorld;
            skipTransforms_ = false;
        }

        if (capturedWidth_ != width || capturedHeight_ != height) {
            stage_ = PipelineStage::Waiting;
            elapsed_ = 0.0f;
            processFrame(frame, width, height);
            return;
        }

        if (stage_ == PipelineStage::FinalFrame)
            return;

        const UIFrameData originalUi = frame.ui;
        const bool revealGameplayUi = stage_ == PipelineStage::Rasterization && settings_.showGameplayUi;
        frame.ui = revealGameplayUi ? originalUi : UIFrameData{};
        frame.selectionOutline.enabled = revealGameplayUi && frame.selectionOutline.enabled;

        if (stage_ >= PipelineStage::LocalToWorld && stage_ <= PipelineStage::ProjectionToViewport) {
            buildWireMesh(width, height);
            frame.draws.clear();
            frame.voxelDrawCount = 0;
            frame.view = Mat4::identity();
            frame.projection = Mat4::identity();
            frame.cameraPosition = Vec3{ 0.0f, 0.0f, 2.0f };
            frame.lighting.sceneLights.clear();
            frame.lighting.directional.ambient = 1.0f;
            frame.lighting.directional.diffuse = 0.0f;
            frame.shadingModel = ShadingModel::BlinnPhong;
            frame.toneMapping.enabled = false;
            frame.clearColor = makeColor(5, 12, 24);
            frame.selectionOutline.enabled = false;
            if (wireMesh_ && wireMesh_->indexCount() > 0)
                frame.draws.push_back(RenderDraw{ wireMesh_.get(), Mat4::identity(),
                                                   meshRevision_, VisualizationMeshId, &wireMaterial_ });
            frame.ui.screenTriangles.insert(frame.ui.screenTriangles.end(),
                                             vertexPointOverlay_.begin(), vertexPointOverlay_.end());
        } else if (stage_ == PipelineStage::Rasterization) {
            applyRasterReveal(frame, width, height);
            // Overlay triangles are rendered AFTER the reveal mask in both backends.
            frame.ui.screenTriangles.insert(frame.ui.screenTriangles.end(),
                                             rasterWireOverlay_.begin(), rasterWireOverlay_.end());
        }
        appendModuleUi(frame);
    }
}
