#include "ui/HotbarHud.h"

#include <algorithm>

#include "ui/HudDrawing.h"

namespace ve
{
    void HotbarHud::append( UIFrameData& ui, const Inventory& inventory, int width, int height ) {
        constexpr int Margin = 12;
        constexpr int Gap = 3;
        const int slotCount = static_cast<int>(inventory.hotbarSize());
        const int slotSize = std::min(48, (width - 2 * Margin - (slotCount - 1) * Gap) / slotCount);
        ui.hotbarOverlay.originY = height - Margin;
        if (slotSize < 32 || height < slotSize + 2 * Margin)
            return;

        const int barWidth = slotCount * slotSize + (slotCount - 1) * Gap;
        const int left = (width - barWidth) / 2;
        const int top = height - Margin - slotSize;
        ui.hotbarBounds = { left, top, barWidth, slotSize };
        ui.hotbarOverlay.originY = top - 8;

        for (int index = 0; index < slotCount; ++index) {
            const int x = left + index * (slotSize + Gap);
            const auto slot = static_cast<std::size_t>(index);
            const bool selected = slot == inventory.selectedHotbar();

            HudDrawing::slot(ui.overlayRectangles, { x, top, slotSize, slotSize }, inventory.at(slot), selected);
        }
    }
}
