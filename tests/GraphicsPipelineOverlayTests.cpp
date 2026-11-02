#include <iostream>
#include <stdexcept>

#include "render/backends/software/FrameBuffer.h"
#include "render/backends/software/SoftwareOverlayRenderer.h"
#include "ui/UIFrameData.h"


namespace
{
    void check( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }
}


int main() {
    using namespace ve;
    FrameBuffer buffer(32, 32);
    const Color32 mask = makeColor(5, 12, 24);
    const Color32 wire = makeColor(120, 225, 255);
    buffer.clear(makeColor(255, 255, 255));

    UIFrameData ui{};
    ui.screenRects.push_back(ScreenFillRect{ 0, 0, 32, 32, mask });
    ui.screenTriangles.push_back(ScreenOverlayTriangle{
        Vec2{ 4.0f, 4.0f }, Vec2{ 25.0f, 4.0f }, Vec2{ 4.0f, 25.0f }, wire
    });
    SoftwareOverlayRenderer::drawScreenRects(buffer, ui);
    SoftwareOverlayRenderer::drawScreenTriangles(buffer, ui);
    check(buffer.pixel(8, 8) == wire, "Wireframe must be above the masked Gameplay frame");
    check(buffer.pixel(30, 30) == mask, "Raster mask must preserve unrevealed pixels");

    ui.screenRects.clear();
    ui.screenTriangles.clear();
    buffer.clear(makeColor(40, 80, 120));
    SoftwareOverlayRenderer::drawScreenTriangles(buffer, ui);
    check(buffer.pixel(8, 8) == makeColor(40, 80, 120), "FinalFrame must preserve original pixels");

    std::cout << "[PASS] GraphicsPipelineOverlayTests\n";
}
