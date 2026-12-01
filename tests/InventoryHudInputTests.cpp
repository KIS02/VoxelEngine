#include <iostream>
#include <stdexcept>

#include "input/ApplicationInput.h"
#include "render/overlay/SoftwareDebugOverlay.h"
#include "ui/HotbarHud.h"
#include "ui/HudDrawing.h"
#include "ui/InventoryHud.h"


namespace
{
    void require( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }
}


int main() {
    try {
        ve::ItemRegistry items;
        ve::Inventory inv(items);
        ve::UIFrameData ui{};
        ve::HotbarHud::append(ui, inv, 800, 600);
        require(ui.overlayRectangles.size() == 9 * 4, "Empty hotbar draws nine slots");

        const auto layout = ve::InventoryLayout::create(400, 300, 2);
        require(layout.has_value(), "Inventory fits compact viewport");
        const auto firstBag = layout->inventorySlot(9);
        const auto lastBag = layout->inventorySlot(35);
        const auto firstQuick = layout->inventorySlot(0);
        require(firstQuick.y > lastBag.y, "Hotbar is below backpack rows");
        require(layout->inventoryAt(firstBag.x, firstBag.y) == 9, "Backpack row one");
        require(layout->inventoryAt(lastBag.x + lastBag.width - 1, lastBag.y) == 35, "Backpack last column");
        require(layout->inventoryAt(firstQuick.x, firstQuick.y) == 0, "Hotbar row four");
        require(!layout->inventoryAt(firstBag.x + firstBag.width, firstBag.y), "Slot gap is not clickable");
        require(!layout->inventoryAt(-1, 0), "Outside window rejected");
        require(!ve::InventoryLayout::create(250, 200, 2), "Invisible panel has no hit targets");

        ve::UIFrameData compactHud{};
        inv.selectHotbar(8);
        ve::HotbarHud::append(compactHud, inv, 400, 300);
        require(compactHud.overlayRectangles.size() == 9 * 4, "Hotbar fits a narrow window");
        const auto& firstSlot = compactHud.overlayRectangles.front().bounds;
        const auto& lastSlot = compactHud.overlayRectangles[8 * 4].bounds;
        const int rightMargin = 400 - lastSlot.x - lastSlot.width;
        require(rightMargin == firstSlot.x || rightMargin == firstSlot.x + 1, "Hotbar is centered");
        require(compactHud.overlayRectangles[8 * 4 + 1].color == ui.overlayRectangles[1].color &&
                compactHud.overlayRectangles[1].color != ui.overlayRectangles[1].color, "Selected border follows selection");

        inv.set(8, ve::ItemStack{ ve::ItemId::Stone, 1 });
        ve::UIFrameData singleItemHud{};
        ve::HotbarHud::append(singleItemHud, inv, 400, 300);
        require(singleItemHud.overlayRectangles.size() > compactHud.overlayRectangles.size(), "Item draws a pixel icon");

        inv.set(8, ve::ItemStack{ ve::ItemId::Stone, 32 });
        ve::UIFrameData stackHud{};
        ve::HotbarHud::append(stackHud, inv, 400, 300);
        require(stackHud.overlayRectangles.size() > singleItemHud.overlayRectangles.size(), "Stack draws a quantity");

        ve::CraftingGrid crafting(items);
        ve::InventoryCursor cursor;
        ve::UIFrameData panelHud{};
        panelHud.crosshair.enabled = true;
        ve::InventoryHud::append(panelHud, *layout, inv, crafting, cursor, 400, 300);
        require(!panelHud.crosshair.enabled && !panelHud.overlayRectangles.empty(), "Inventory draws a modal panel");
        cursor.leftClick(inv, 8);
        ve::UIFrameData carriedHud{};
        ve::InventoryHud::append(carriedHud, *layout, inv, crafting, cursor, 400, 300, 399, 299);
        const auto& lastPixel = carriedHud.overlayRectangles.back().bounds;
        require(lastPixel.x + lastPixel.width <= 400 && lastPixel.y + lastPixel.height <= 300,
                "Carried item remains inside viewport at the edge");

        ve::FrameBuffer referenceFont(80, 64);
        ve::FrameBuffer hudFont(80, 64);
        referenceFont.clear(ve::makeColor(0, 0, 0));
        hudFont.clear(ve::makeColor(0, 0, 0));
        ve::DebugOverlaySettings referenceText;
        referenceText.enabled = true;
        referenceText.lines = { "A32" };
        ve::SoftwareDebugOverlay::draw(referenceFont, referenceText);
        std::vector<ve::OverlayRectangle> hudText;
        ve::HudDrawing::text(hudText, 20, 20, "A32", ve::makeColor(115, 220, 255));
        ve::SoftwareDebugOverlay::draw(hudFont, hudText);
        for (int y = 20; y < 35; ++y) {
            for (int x = 20; x < 60; ++x)
                require(hudFont.pixel(x, y) == referenceFont.pixel(x, y), "HUD text matches existing pixel font");
        }

        ve::ApplicationInput input;
        ve::InputSnapshot snap{};
        snap.toggleInventory = true;
        require(input.process(snap, true, false).toggleInventory, "Inventory toggle edge");
        require(!input.process(snap, false, true).toggleInventory, "No repeated toggle while held");
        snap.toggleInventory = false;
        snap.leftMouse = true;
        const ve::InputActions click = input.process(snap, false, true);
        require(click.inventoryLeft && !click.breakBlock && !click.captureCursor,
                "Inventory click never breaks blocks or captures cursor");
        snap.leftMouse = false;
        snap.escape = true;
        const auto escape = input.process(snap, false, true);
        require(escape.closeInventory && !escape.pauseRequested, "ESC closes inventory before pausing");
        std::cout << "[PASS] Inventory HUD and Input focus contract\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
