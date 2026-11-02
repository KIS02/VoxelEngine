#pragma once


namespace ve
{
    class FrameBuffer;
    class DepthBuffer;
    class Viewport;
    struct RenderFrame;
    struct CrosshairSettings;
    struct UIFrameData;


    class SoftwareOverlayRenderer {
        public:
            static void drawSelectionOutline( FrameBuffer& frameBuffer, const DepthBuffer& depthBuffer,
                                              const Viewport& viewport, const RenderFrame& frame );

            static void drawScreenRects( FrameBuffer& frameBuffer, const UIFrameData& ui );
            static void drawScreenTriangles( FrameBuffer& frameBuffer, const UIFrameData& ui );

            static void drawCrosshair( FrameBuffer& frameBuffer, const CrosshairSettings& settings );
    };
}
