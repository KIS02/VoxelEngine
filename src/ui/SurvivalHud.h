#pragma once

#include "gameplay/player/PlayerState.h"
#include "ui/UIFrameData.h"


namespace ve
{
    class SurvivalHud {
        public:
            static void append( UIFrameData& ui, const PlayerState& player );
    };
}
