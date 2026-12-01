#pragma once

#include "gameplay/crafting/CraftingGrid.h"
#include "ui/UIFrameData.h"

namespace ve
{
    class InventoryLayout {
        private:
            ScreenRect panel_{};
            int slotSize_ = 0;
            int craftingWidth_ = 0;

            InventoryLayout( ScreenRect panel, int slotSize, int craftingWidth )
                : panel_(panel), slotSize_(slotSize), craftingWidth_(craftingWidth) { }

        public:
            static constexpr int SlotCount = 36;

            static std::optional<InventoryLayout> create( int width, int height, int craftingWidth );
            static bool contains( const ScreenRect& bounds, int x, int y );

            const ScreenRect& panel() const { return panel_; }
            ScreenRect inventorySlot( int index ) const;
            ScreenRect craftingSlot( int index ) const;
            ScreenRect resultSlot() const;
            std::optional<std::size_t> inventoryAt( int x, int y ) const;
            std::optional<std::size_t> craftingAt( int x, int y ) const;
    };

    class InventoryHud {
        public:
            static void append( UIFrameData& ui, const InventoryLayout& layout,
                                const Inventory& inventory, const CraftingGrid& crafting,
                                const InventoryCursor& cursor, int width, int height,
                                int pointerX = -1, int pointerY = -1 );
    };
}
