#include "ui/HudDrawing.h"

#include <algorithm>
#include <array>
#include <string>

#include "render/overlay/SoftwareDebugOverlay.h"

namespace ve
{
    namespace
    {
        using Sprite = std::array<std::string_view, 12>;
        using Palette = std::array<Color32, 5>;

        constexpr Sprite Block{
            ".....oo.....", "...ooaaoo...", ".ooaabaaaoo.", "oaaaabaaaaao",
            "ooaaaaaaaoco", "odbooaaoodco", "oddboodcdcco", "odddoodccdco",
            "odbdoodcccco", ".oddoocdcco.", "...ooocoo...", ".....oo....."
        };

        constexpr Sprite GrassBlock{
            ".....oo.....", "...ooaaoo...", ".ooaabaaaoo.", "oaaaabaaaaao",
            "ooaaaaaaaobo", "oaboooaoobbo", "oddboobcdbbo", "odddoodccdco",
            "odbdoodcccco", ".oddoocdcco.", "...ooocoo...", ".....oo....."
        };

        constexpr Sprite Table{
            ".....oo.....", "...ooaaoo...", ".ooababbaoo.", "oabababbbaao",
            "ooaaaabaaboo", "odooaaooodco", "odddooodcdco", "ododoodcodco",
            "oddbbodcccco", ".oddoocdcco.", "...ooocoo...", ".....oo....."
        };

        constexpr Sprite Pickaxe{
            "............", "..oooooo....", ".oaabbbco...", "..ooobbbao..",
            ".....oobbo..", "....odocbo..", "...odo..co..", "..odo...oo..",
            ".odo........", "odo.........", ".o..........", "............"
        };

        constexpr Sprite Axe{
            ".......oo...", ".....ooaao..", "....oaabbaoo", "....obbbbo..",
            ".....occo...", "....odoo....", "...odo......", "..odo.......",
            ".odo........", "odo.........", ".o..........", "............"
        };

        constexpr Sprite Shovel{
            ".......ooo..", "......oaabo.", ".....oaabbo.", ".....obbcco.",
            ".....occco..", "....odooo...", "...odo......", "..odo.......",
            ".odo........", "odo.........", ".o..........", "............"
        };

        constexpr Sprite Bread{
            "............", ".....oooo...", "...ooaaaao..", "..oaabaaaco.",
            ".oabbaaabaco", "oabaaabaabco", "oaaaabbaaaco", "oabaaaaadcco",
            "oddddddccco.", ".oodddccoo..", "...ooooo....", "............"
        };

        constexpr Sprite Torch{
            "......o.....", ".....oao.o..", "....oaabobo.", "....obbaboo.",
            ".....obbao..", ".....ocoo...", "....odco....", "...odco.....",
            "..odco......", ".odco.......", ".ooo........", "............"
        };

        constexpr Color32 Outline = makeColor(23, 19, 21);
        constexpr Palette GrassColors{
            Outline, makeColor(125, 177, 83), makeColor(76, 126, 58),
            makeColor(79, 54, 47), makeColor(119, 79, 56)
        };
        constexpr Palette DirtColors{
            Outline, makeColor(165, 111, 78), makeColor(191, 138, 91),
            makeColor(92, 59, 49), makeColor(129, 82, 60)
        };
        constexpr Palette StoneColors{
            Outline, makeColor(160, 168, 175), makeColor(192, 197, 200),
            makeColor(75, 84, 94), makeColor(115, 124, 135)
        };
        constexpr Palette WoodColors{
            Outline, makeColor(221, 174, 104), makeColor(174, 119, 66),
            makeColor(111, 71, 44), makeColor(151, 97, 57)
        };
        constexpr Palette BreadColors{
            Outline, makeColor(241, 187, 97), makeColor(255, 220, 145),
            makeColor(133, 66, 44), makeColor(188, 106, 54)
        };
        constexpr Palette TorchColors{
            Outline, makeColor(255, 218, 116), makeColor(247, 131, 55),
            makeColor(105, 65, 42), makeColor(170, 114, 67)
        };

        void drawSprite( std::vector<OverlayRectangle>& rectangles, int x, int y, int scale,
                         const Sprite& sprite, const Palette& palette ) {
            for (std::size_t row = 0; row < sprite.size(); ++row) {
                const std::string_view pixels = sprite[row];
                for (std::size_t start = 0; start < pixels.size();) {
                    const char pixel = pixels[start];
                    std::size_t end = start + 1;
                    while (end < pixels.size() && pixels[end] == pixel)
                        ++end;
                    if (pixel != '.') {
                        const auto color = palette[pixel == 'o' ? 0 : pixel - 'a' + 1];
                        rectangles.push_back({ { x + static_cast<int>(start) * scale,
                                                 y + static_cast<int>(row) * scale,
                                                 static_cast<int>(end - start) * scale, scale }, color });
                    }
                    start = end;
                }
            }
        }

        void drawItem( std::vector<OverlayRectangle>& rectangles, int x, int y, int scale, ItemId id ) {
            switch (id) {
                case ItemId::Grass: drawSprite(rectangles, x, y, scale, GrassBlock, GrassColors); break;
                case ItemId::Dirt: drawSprite(rectangles, x, y, scale, Block, DirtColors); break;
                case ItemId::Stone: drawSprite(rectangles, x, y, scale, Block, StoneColors); break;
                case ItemId::CraftingTable: drawSprite(rectangles, x, y, scale, Table, WoodColors); break;
                case ItemId::WoodenPickaxe: drawSprite(rectangles, x, y, scale, Pickaxe, WoodColors); break;
                case ItemId::WoodenAxe: drawSprite(rectangles, x, y, scale, Axe, WoodColors); break;
                case ItemId::WoodenShovel: drawSprite(rectangles, x, y, scale, Shovel, WoodColors); break;
                case ItemId::Bread: drawSprite(rectangles, x, y, scale, Bread, BreadColors); break;
                case ItemId::Torch: drawSprite(rectangles, x, y, scale, Torch, TorchColors); break;
                case ItemId::None: break;
            }
        }

    }

    void HudDrawing::text( std::vector<OverlayRectangle>& rectangles, int x, int y,
                           std::string_view label, Color32 color, int scale ) {
        for (char character : label) {
            const auto glyph = SoftwareDebugOverlay::glyphRows(character);
            for (int row = 0; row < OverlayFontMetrics::GlyphPixelHeight; ++row) {
                int start = 0;
                for (int column = 0; column <= OverlayFontMetrics::GlyphPixelWidth; ++column) {
                    if (column < OverlayFontMetrics::GlyphPixelWidth &&
                        SoftwareDebugOverlay::glyphPixel(glyph, column, row))
                        continue;
                    if (column > start)
                        rectangles.push_back({ { x + start * scale, y + row * scale,
                                                 (column - start) * scale, scale }, color });
                    start = column + 1;
                }
            }
            x += OverlayFontMetrics::CharacterAdvance * scale;
        }
    }

    void HudDrawing::item( std::vector<OverlayRectangle>& rectangles, const ScreenRect& bounds,
                           const ItemStack& stack ) {
        const int scale = std::max(1, (bounds.width - 8) / 12);
        drawItem(rectangles, bounds.x + (bounds.width - 12 * scale) / 2,
                 bounds.y + (bounds.height - 12 * scale) / 2 - 1, scale, stack.id);
        if (stack.count > 1) {
            const std::string count = std::to_string(stack.count);
            const int x = std::max(bounds.x + 2, bounds.x + bounds.width - 3 - textWidth(count));
            const int y = bounds.y + bounds.height - 2 - OverlayFontMetrics::GlyphPixelHeight;
            text(rectangles, x + 1, y + 1, count, makeColor(18, 17, 23));
            text(rectangles, x, y, count, makeColor(255, 251, 229));
        }
    }

    void HudDrawing::slot( std::vector<OverlayRectangle>& rectangles, const ScreenRect& bounds,
                           const std::optional<ItemStack>& stack, bool selected, bool hovered ) {
        const auto [x, y, width, height] = bounds;
        rectangles.push_back({ bounds, makeColor(22, 23, 29) });
        const Color32 border = selected ? makeColor(249, 214, 140)
            : hovered ? makeColor(187, 191, 204) : makeColor(125, 124, 130);
        rectangles.push_back({ { x + 1, y + 1, width - 2, height - 2 }, border });
        const Color32 face = hovered ? makeColor(78, 81, 94)
            : selected ? makeColor(78, 65, 56) : makeColor(57, 58, 66);
        rectangles.push_back({ { x + 3, y + 3, width - 6, height - 6 }, face });
        rectangles.push_back({ { x + 4, y + 4, width - 8, 2 }, makeColor(39, 39, 47) });
        if (stack)
            item(rectangles, bounds, *stack);
    }
}
