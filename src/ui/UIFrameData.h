#pragma once

#include <string>

#include "math/Vec2.h"
#include <vector>

#include "math/Color.h"


namespace ve
{
    struct CrosshairSettings
    {
        bool enabled = false;

        Color32 color = makeColor(255, 255, 255);

        int armLength = 7;
        int thickness = 3;
    };


    struct DebugOverlaySettings
    {
        bool enabled = false;
        std::vector<std::string> lines{};
        int originX = 12;
        int originY = 12;
    };


    struct ScreenFillRect
    {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        Color32 color = makeColor(0, 0, 0);
    };


    struct ScreenOverlayTriangle
    {
        Vec2 a{};
        Vec2 b{};
        Vec2 c{};
        Color32 color = makeColor(255, 255, 255);
    };


    struct UIFrameData
    {
        std::vector<ScreenFillRect> screenRects{};
        std::vector<ScreenOverlayTriangle> screenTriangles{};
        std::vector<DebugOverlaySettings> additionalDebugOverlays{};
        CrosshairSettings crosshair{};
        DebugOverlaySettings debugOverlay{};
        DebugOverlaySettings inventoryOverlay{};
        DebugOverlaySettings hotbarOverlay{};
    };
}
