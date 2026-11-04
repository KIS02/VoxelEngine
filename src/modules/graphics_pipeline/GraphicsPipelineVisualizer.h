#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "assets/material/MaterialData.h"
#include "assets/mesh/MeshData.h"
#include "assets/texture/Texture2D.h"
#include "math/Vec2.h"
#include "modules/IModule.h"
#include "ui/UIFrameData.h"


namespace ve
{
    enum class PipelineStage
    {
        Waiting,
        LocalToWorld,
        WorldToView,
        ViewToProjection,
        ProjectionToViewport,
        Rasterization,
        FinalFrame,
        Stopped
    };

    struct GraphicsPipelineSettings
    {
        float transformSeconds = 5.0f;
        float rasterSeconds = 5.0f;
        float wireThicknessPixels = 0.85f;
        float pointSizePixels = 4.0f;
        bool showModuleUi = true;
        bool showGameplayUi = false;
        bool keyboardInterrupt = true;
        int maxTriangles = 1<<16; // Per visible Chunk; subject to a global safety budget.
    };

    class GraphicsPipelineVisualizer final : public IModule {
        private:
            struct AnimatedVertex
            {
                std::array<Vec2, 5> positions{};
                bool visible = true;
            };

            GraphicsPipelineSettings settings_{};
            PipelineStage stage_ = PipelineStage::Stopped;
            float elapsed_ = 0.0f;
            int capturedWidth_ = 0;
            int capturedHeight_ = 0;
            std::size_t capturedChunkCount_ = 0;
            std::vector<AnimatedVertex> vertices_{};
            std::vector<std::uint32_t> edgeIndices_{};
            std::vector<std::uint32_t> pointIndices_{};
            std::vector<ScreenOverlayTriangle> rasterWireOverlay_{};
            std::vector<ScreenOverlayTriangle> vertexPointOverlay_{};
            std::unique_ptr<MeshData> wireMesh_{};
            Texture2D whiteTexture_{ 1, 1 };
            MaterialData wireMaterial_{};
            std::uint64_t meshRevision_ = 1;
            PipelineStage lastWireStage_ = PipelineStage::Stopped;
            int lastWireProgressStep_ = -1;
            bool skipTransforms_ = false;
            bool previousF4_ = false;
            bool previousF5_ = false;
            bool previousF6_ = false;
            bool previousF7_ = false;

            bool capture( const RenderFrame& frame, int width, int height );
            void buildWireMesh( int width, int height );
            void buildRasterWireOverlay( int width, int height );
            void appendModuleUi( RenderFrame& frame ) const;
            void applyRasterReveal( RenderFrame& frame, int width, int height ) const;
            static float clamp01( float value );


        public:
            explicit GraphicsPipelineVisualizer( GraphicsPipelineSettings settings = {} );

            ModuleCommand processInput( const ModuleInput& input ) override;
            void start() override;
            void stop() override;
            bool running() const override;
            bool pausesScene() const override;
            void update( float deltaTime ) override;
            void processFrame( RenderFrame& frame, int width, int height ) override;

            PipelineStage stage() const;
            float stageProgress() const;
            std::size_t capturedChunkCount() const;
            const GraphicsPipelineSettings& settings() const;
            void setShowModuleUi( bool enabled );
            void setShowGameplayUi( bool enabled );
            void setKeyboardInterrupt( bool enabled );
            bool interrupt();
    };
}
