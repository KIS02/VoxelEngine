#include "ui/SurvivalHud.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace ve
{
    namespace
    {
        using Icon = std::array<std::uint8_t, 8>;

        constexpr Icon Heart{
            0b00000000, 0b01100110, 0b11111111, 0b11111111,
            0b01111110, 0b00111100, 0b00011000, 0b00000000
        };
        constexpr Icon Loaf{
            0b00000000, 0b00011100, 0b00111110, 0b01101011,
            0b11010111, 0b11111110, 0b01111100, 0b00000000
        };
        constexpr Icon Bolt{
            0b00001110, 0b00011100, 0b00111000, 0b01111110,
            0b00011100, 0b00111000, 0b00110000, 0b00100000
        };

        void drawMeter( std::vector<OverlayRectangle>& hud, const ScreenRect& panel,
                        const Icon& icon, Color32 color, float value, float maximum ) {
            constexpr int Pixel = 2;
            constexpr int Padding = 4;
            const int iconX = panel.x + Padding;
            const int iconY = panel.y + Padding;
            const int trackX = iconX + static_cast<int>(icon.size()) * Pixel + Padding;
            const int trackY = panel.y + 8;
            const int trackWidth = panel.x + panel.width - Padding - trackX;

            hud.push_back({ panel, makeColor(22, 23, 29) });
            hud.push_back({ { panel.x + 1, panel.y + 1, panel.width - 2, panel.height - 2 },
                            makeColor(57, 58, 66) });
            hud.push_back({ { trackX, trackY, trackWidth, 8 }, makeColor(30, 31, 38) });

            for (int row = 0; row < static_cast<int>(icon.size()); ++row) {
                for (int column = 0; column < 8; ++column) {
                    if ((icon[row] & (1u << (7 - column))) != 0)
                        hud.push_back({ { iconX + column * Pixel, iconY + row * Pixel, Pixel, Pixel }, color });
                }
            }

            if (!std::isfinite(value) || !std::isfinite(maximum) || maximum <= 0.0f)
                return;

            const float fraction = std::clamp(value, 0.0f, maximum) / maximum;
            const int filled = static_cast<int>(std::round(fraction * (trackWidth - 2)));
            if (filled > 0)
                hud.push_back({ { trackX + 1, trackY + 1, filled, 6 }, color });
        }
    }

    void SurvivalHud::append( UIFrameData& ui, const PlayerState& player ) {
        if (player.mode != GameMode::Survival)
            return;

        ui.hotbarOverlay.enabled = true;
        ui.hotbarOverlay.lines.push_back(player.alive ? "F: EAT SELECTED FOOD" : "YOU DIED  -  PRESS R TO RESPAWN");

        constexpr int Height = 24;
        constexpr int Gap = 4;
        const ScreenRect& hotbar = ui.hotbarBounds;
        const int y = hotbar.y - Gap - Height;
        const int availableWidth = hotbar.width - 2 * Gap;
        const int width = availableWidth / 3;
        if (width < 36 || y < 0)
            return;

        const int startX = hotbar.x;
        const int step = width + Gap;
        drawMeter(ui.overlayRectangles, { startX, y, width, Height }, Heart, makeColor(245, 105, 104),
                  player.health, player.stats.maxHealth);
        drawMeter(ui.overlayRectangles, { startX + step, y, width, Height }, Loaf, makeColor(238, 175, 96),
                  player.hunger, player.stats.maxHunger);
        drawMeter(ui.overlayRectangles, { startX + step * 2, y, availableWidth - width * 2, Height }, Bolt,
                  makeColor(114, 216, 168), player.stamina, player.stats.maxStamina);
        ui.hotbarOverlay.originY = y - 8;
    }
}
