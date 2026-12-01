#pragma once

#include <optional>
#include <string_view>

#include "gameplay/items/ItemStack.h"
#include "render/overlay/OverlayFontMetrics.h"
#include "ui/UIFrameData.h"

namespace ve
{
    class HudDrawing {
        public:
            static int textWidth( std::string_view label, int scale = 1 ) {
                return static_cast<int>(label.size()) * OverlayFontMetrics::CharacterAdvance * scale;
            }

            static void text( std::vector<OverlayRectangle>& rectangles, int x, int y,
                              std::string_view label, Color32 color, int scale = 1 );
            static void item( std::vector<OverlayRectangle>& rectangles, const ScreenRect& bounds,
                              const ItemStack& stack );
            static void slot( std::vector<OverlayRectangle>& rectangles, const ScreenRect& bounds,
                              const std::optional<ItemStack>& stack, bool selected = false,
                              bool hovered = false );
    };
}
