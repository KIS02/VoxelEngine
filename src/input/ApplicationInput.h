#pragma once

#include "scene/camera/CameraController.h"


namespace ve
{
    struct InputSnapshot
    {
        bool escape = false;
        bool debugOverlay = false;
        bool toggleGameMode = false;
        bool respawn = false;
        bool leftMouse = false;
        bool breakHeld = false;
        bool toggleInventory = false;
        bool dropSelected = false;
        bool consumeFood = false;
        int hotbarNumber = -1;
        int hotbarScroll = 0;
        int cursorX = -1;
        int cursorY = -1;
        bool shiftHeld = false;
        bool rightMouse = false;
        CameraMovementInput movement{};
    };


    struct InputActions
    {
        bool captureCursor = false;
        bool pauseRequested = false;
        bool toggleInventory = false;
        bool closeInventory = false;
        bool dropSelected = false;
        bool consumeFood = false;
        int hotbarNumber = -1;
        int hotbarScroll = 0;
        int cursorX = -1;
        int cursorY = -1;
        bool shiftHeld = false;
        bool inventoryLeft = false;
        bool inventoryRight = false;
        int renderWidth = 0;
        int renderHeight = 0;
        bool toggleDebugOverlay = false;
        bool toggleGameMode = false;
        bool respawn = false;
        bool breakBlock = false;
        bool breakHeld = false;
        bool placeBlock = false;
        CameraMovementInput movement{};
    };


    class ApplicationInput {
        private:
            bool previousEscape_ = false;
            bool previousDebugOverlay_ = false;
            bool previousGameMode_ = false;
            bool previousRespawn_ = false;
            bool previousInventory_ = false;
            bool previousDrop_ = false;
            bool previousFood_ = false;
            bool previousLeftMouse_ = false;
            bool previousRightMouse_ = false;


        public:
            InputActions process( const InputSnapshot& snapshot, bool cursorCaptured,
                                  bool inventoryOpen = false );

            void reset();
    };
}
