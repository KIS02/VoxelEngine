#pragma once

#include <vector>


namespace ve
{
    struct RenderFrame;
    struct CrosshairSettings;
    struct ScreenFillRect;
    struct ScreenOverlayTriangle;


    class OpenGLOverlayRenderer {
        private:
            unsigned int outlineProgram_ = 0;
            unsigned int outlineVao_ = 0;
            unsigned int outlineVbo_ = 0;
            unsigned int screenProgram_ = 0;
            unsigned int screenVao_ = 0;
            unsigned int screenVbo_ = 0;


        public:
            OpenGLOverlayRenderer() = default;
            ~OpenGLOverlayRenderer();

            OpenGLOverlayRenderer( const OpenGLOverlayRenderer& ) = delete;
            OpenGLOverlayRenderer& operator=( const OpenGLOverlayRenderer& ) = delete;

            void initialize();
            void drawSelectionOutline( const RenderFrame& frame );
            void drawScreenRects( const std::vector<ScreenFillRect>& rectangles, int width, int height );
            void drawScreenTriangles( const std::vector<ScreenOverlayTriangle>& triangles, int width, int height );
            void drawCrosshair( const CrosshairSettings& settings, int width, int height );
    };
}
