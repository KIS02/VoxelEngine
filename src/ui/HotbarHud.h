#pragma once

#include "gameplay/items/Inventory.h"
#include "ui/UIFrameData.h"

namespace ve
{
    class HotbarHud {
        public:
            static void append( UIFrameData& ui, const Inventory& inventory, int width, int height );
    };
}
