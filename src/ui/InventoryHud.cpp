#include "ui/InventoryHud.h"

#include <algorithm>
#include <string>

#include "ui/HudDrawing.h"

namespace ve
{
    namespace
    {
        constexpr int Gap = 3;
        constexpr int Padding = 12;
        constexpr int Columns = 9;
        constexpr int CraftTop = 32;
        constexpr int BagTop = 51;
        constexpr int RowSeparation = 5;
        constexpr int FrameWidth = 2 * Padding - Gap;
        constexpr int FrameHeight = 74;
        constexpr Color32 Ink = makeColor(244, 237, 220);
        constexpr Color32 Secondary = makeColor(186, 190, 201);
        constexpr Color32 Accent = makeColor(249, 214, 140);
        constexpr Color32 Outline = makeColor(22, 23, 29);
    }

    std::optional<InventoryLayout> InventoryLayout::create( int width, int height, int craftingWidth ) {
        constexpr int ScreenMargin = 8;
        constexpr int Rows = 7;
        const int step = std::min({ 44 + Gap, (width - 2 * ScreenMargin - FrameWidth) / Columns,
                                   (height - 2 * ScreenMargin - FrameHeight) / Rows });
        const int slotSize = step - Gap;
        if (slotSize < 24 || (craftingWidth != 2 && craftingWidth != 3))
            return std::nullopt;

        const int panelWidth = Columns * step + FrameWidth;
        const int panelHeight = Rows * step + FrameHeight;
        return InventoryLayout({ (width - panelWidth) / 2, (height - panelHeight) / 2,
                                 panelWidth, panelHeight }, slotSize, craftingWidth);
    }

    bool InventoryLayout::contains( const ScreenRect& bounds, int x, int y ) {
        return x >= bounds.x && x < bounds.x + bounds.width &&
               y >= bounds.y && y < bounds.y + bounds.height;
    }

    ScreenRect InventoryLayout::inventorySlot( int index ) const {
        const int step = slotSize_ + Gap;
        const int x = panel_.x + Padding + (index % Columns) * step;
        const int bagY = panel_.y + BagTop + 3 * step;
        const int y = index < Columns ? bagY + 3 * step + RowSeparation
                                      : bagY + (index / Columns - 1) * step;
        return { x, y, slotSize_, slotSize_ };
    }

    ScreenRect InventoryLayout::craftingSlot( int index ) const {
        const int step = slotSize_ + Gap;
        const int y = panel_.y + CraftTop + (3 - craftingWidth_) * step / 2;
        return { panel_.x + Padding + (index % craftingWidth_) * step,
                 y + (index / craftingWidth_) * step, slotSize_, slotSize_ };
    }

    ScreenRect InventoryLayout::resultSlot() const {
        const int step = slotSize_ + Gap;
        return { panel_.x + Padding + 4 * step, panel_.y + CraftTop + step, slotSize_, slotSize_ };
    }

    std::optional<std::size_t> InventoryLayout::inventoryAt( int x, int y ) const {
        for (int index = 0; index < SlotCount; ++index) {
            if (contains(inventorySlot(index), x, y))
                return static_cast<std::size_t>(index);
        }
        return std::nullopt;
    }

    std::optional<std::size_t> InventoryLayout::craftingAt( int x, int y ) const {
        for (int index = 0; index < craftingWidth_ * craftingWidth_; ++index) {
            if (contains(craftingSlot(index), x, y))
                return static_cast<std::size_t>(index);
        }
        return std::nullopt;
    }

    void InventoryHud::append( UIFrameData& ui, const InventoryLayout& layout,
                                const Inventory& inventory, const CraftingGrid& crafting,
                                const InventoryCursor& cursor, int width, int height,
                                int pointerX, int pointerY ) {
        ui.crosshair.enabled = false;
        auto& hud = ui.overlayRectangles;
        const auto [x, y, panelWidth, panelHeight] = layout.panel();
        hud.push_back({ layout.panel(), Outline });
        hud.push_back({ { x + 1, y + 1, panelWidth - 2, panelHeight - 2 }, makeColor(114, 112, 122) });
        hud.push_back({ { x + 3, y + 3, panelWidth - 6, panelHeight - 6 }, makeColor(39, 41, 49) });

        const int contentX = x + Padding;
        const int contentRight = x + panelWidth - Padding;
        const std::string_view close = "E / ESC CLOSE";
        HudDrawing::text(hud, contentX, y + 10, crafting.width() == 3 ? "WORKBENCH" : "CRAFTING", Ink);
        HudDrawing::text(hud, contentRight - HudDrawing::textWidth(close), y + 10, close, Secondary);
        HudDrawing::text(hud, contentX, layout.inventorySlot(9).y - 14, "INVENTORY", Ink);
        constexpr std::string_view Controls = "SHIFT+CLICK MOVE / RIGHT CLICK SPLIT";
        HudDrawing::text(hud, contentX, y + panelHeight - 15,
                         HudDrawing::textWidth(Controls) <= contentRight - contentX
                             ? Controls : "SHIFT MOVE / RIGHT SPLIT", Secondary);

        const auto bagHover = layout.inventoryAt(pointerX, pointerY);
        const auto craftHover = layout.craftingAt(pointerX, pointerY);
        for (int index = 0; index < InventoryLayout::SlotCount; ++index) {
            const auto slot = static_cast<std::size_t>(index);
            HudDrawing::slot(hud, layout.inventorySlot(index), inventory.at(slot),
                             slot == inventory.selectedHotbar(), slot == bagHover);
        }
        for (int index = 0; index < crafting.width() * crafting.width(); ++index) {
            const auto slot = static_cast<std::size_t>(index);
            HudDrawing::slot(hud, layout.craftingSlot(index), crafting.slots().at(slot), false, slot == craftHover);
        }

        const ScreenRect result = layout.resultSlot();
        const auto preview = crafting.preview();
        const bool resultHover = InventoryLayout::contains(result, pointerX, pointerY);
        const int arrowX = result.x - result.width - Gap;
        const int arrowY = result.y + result.height / 2;
        const Color32 arrowColor = preview ? Accent : Secondary;
        hud.push_back({ { arrowX, arrowY - 1, 14, 3 }, arrowColor });
        hud.push_back({ { arrowX + 10, arrowY - 5, 3, 11 }, arrowColor });
        hud.push_back({ { arrowX + 13, arrowY - 3, 3, 7 }, arrowColor });
        hud.push_back({ { arrowX + 16, arrowY - 1, 2, 3 }, arrowColor });
        constexpr std::string_view ResultLabel = "RESULT";
        HudDrawing::text(hud, result.x + (result.width - HudDrawing::textWidth(ResultLabel)) / 2,
                         result.y - 14, ResultLabel, Secondary);
        HudDrawing::slot(hud, result, preview, preview.has_value(), resultHover);

        const int fullRecipeWidth = HudDrawing::textWidth("4 STONE=TABLE");
        const int recipeRoom = contentRight - (result.x + result.width);
        const bool fullRecipes = recipeRoom >= fullRecipeWidth + 8;
        const int recipeX = contentRight - (fullRecipes ? fullRecipeWidth : HudDrawing::textWidth("3X3 TOOLS"));
        int recipeY = y + CraftTop + 6;
        HudDrawing::text(hud, recipeX, recipeY, "RECIPES", Ink);
        const std::string_view recipes[] = { fullRecipes ? "4 DIRT=GRASS" : "4 DIRT",
                                             fullRecipes ? "4 STONE=TABLE" : "4 STONE",
                                             fullRecipes ? "2 GRASS=BREAD" : "2 GRASS", "3X3 TOOLS" };
        for (const auto recipe : recipes) {
            recipeY += OverlayFontMetrics::LineAdvance;
            HudDrawing::text(hud, recipeX, recipeY, recipe, Secondary);
        }

        if (!InventoryLayout::contains({ 0, 0, width, height }, pointerX, pointerY))
            return;

        if (cursor.carried()) {
            const int size = result.width;
            HudDrawing::item(hud, { std::min(pointerX + 5, width - size),
                                     std::min(pointerY + 5, height - size), size, size }, *cursor.carried());
            return;
        }

        const auto& hovered = bagHover ? inventory.at(*bagHover)
            : craftHover ? crafting.slots().at(*craftHover) : preview;
        if (!hovered || (!bagHover && !craftHover && !resultHover))
            return;

        std::string label = inventory.registry().definition(hovered->id).name;
        label += " X" + std::to_string(hovered->count);
        constexpr int TooltipPadding = 6;
        constexpr int TooltipHeight = 2 * TooltipPadding + OverlayFontMetrics::GlyphPixelHeight;
        const int maxCharacters = (width - 2 * TooltipPadding) / OverlayFontMetrics::CharacterAdvance;
        label.resize(std::min(label.size(), static_cast<std::size_t>(maxCharacters)));
        const int tooltipWidth = HudDrawing::textWidth(label) + 2 * TooltipPadding;
        const int tooltipX = std::min(pointerX + 10, width - tooltipWidth);
        const int tooltipY = pointerY + 10 + TooltipHeight <= height
            ? pointerY + 10 : std::max(0, pointerY - TooltipHeight);
        hud.push_back({ { tooltipX, tooltipY, tooltipWidth, TooltipHeight }, Outline });
        HudDrawing::text(hud, tooltipX + TooltipPadding, tooltipY + TooltipPadding, label, Ink);
    }
}
