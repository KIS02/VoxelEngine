#pragma once

#include <string>
#include <vector>

#include "math/Color.h"
#include "render/overlay/CrosshairGeometry.h"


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


    struct OverlayRectangle
    {
        ScreenRect bounds;
        Color32 color;
    };


    struct UIFrameData
    {
        CrosshairSettings crosshair{};
        DebugOverlaySettings debugOverlay{};
        DebugOverlaySettings hotbarOverlay{};
        ScreenRect hotbarBounds{};
        std::vector<OverlayRectangle> overlayRectangles{};
    };
}
