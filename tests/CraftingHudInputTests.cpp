#include <algorithm>
#include <iostream>
#include <stdexcept>

#include "input/ApplicationInput.h"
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
        ve::CraftingGrid crafting(items);
        ve::Inventory inventory(items);
        ve::InventoryCursor cursor;
        const auto layout = ve::InventoryLayout::create(800, 600, crafting.width()).value();
        const auto first = layout.craftingSlot(0);
        const auto last = layout.craftingSlot(3);
        const auto result = layout.resultSlot();
        require(layout.craftingAt(first.x, first.y) == 0, "2x2 top-left slot");
        require(layout.craftingAt(last.x, last.y) == 3, "2x2 bottom-right slot");
        require(!layout.craftingAt(last.x + last.width + 3, last.y), "2x2 excludes third column");
        require(!layout.craftingAt(result.x, result.y) && !layout.inventoryAt(result.x, result.y),
                "Output slot does not overlap ingredient or inventory slots");

        ve::UIFrameData empty{};
        ve::InventoryHud::append(empty, layout, inventory, crafting, cursor, 800, 600);
        crafting.slots().set(0, ve::ItemStack{ ve::ItemId::Grass, 1 });
        crafting.slots().set(1, ve::ItemStack{ ve::ItemId::Grass, 1 });
        ve::UIFrameData ready{};
        ve::InventoryHud::append(ready, layout, inventory, crafting, cursor, 800, 600);
        const auto pixelsInResult = [&]( const ve::UIFrameData& ui ) {
            return std::count_if(ui.overlayRectangles.begin(), ui.overlayRectangles.end(), [&]( const auto& rect ) {
                return ve::InventoryLayout::contains(result, rect.bounds.x, rect.bounds.y);
            });
        };
        require(pixelsInResult(ready) > pixelsInResult(empty), "Matching recipe draws output icon and quantity");
        require(crafting.craft(inventory) && inventory.at(0)->id == ve::ItemId::Bread &&
                inventory.at(0)->count == 2, "Output transfers to the player inventory");

        crafting.setWorkbench(true);
        const auto workbench = ve::InventoryLayout::create(400, 300, crafting.width()).value();
        const auto ninth = workbench.craftingSlot(8);
        const auto workbenchResult = workbench.resultSlot();
        require(workbench.craftingAt(ninth.x, ninth.y) == 8, "3x3 third row third column");
        require(!workbench.craftingAt(workbenchResult.x, workbenchResult.y), "3x3 output has its own slot");

        ve::ApplicationInput input;
        ve::InputSnapshot snapshot{};
        snapshot.leftMouse = true;
        const auto actions = input.process(snapshot, false, true);
        require(actions.inventoryLeft && !actions.breakHeld && !actions.breakBlock,
                "Crafting clicks must not mine, walk, or capture the cursor");
        std::cout << "[PASS] 2x2/3x3 UI, output button, block input isolation\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
