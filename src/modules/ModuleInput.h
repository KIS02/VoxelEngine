#pragma once

#include <array>
#include <cstddef>

#include "platform/window/Window.h"


namespace ve
{
    struct ModuleInput
    {
        std::array<bool, static_cast<std::size_t>(Key::Digit9) + 1> keys{};


        bool down( Key key ) const {
            return keys[static_cast<std::size_t>(key)];
        }

        void set( Key key, bool pressed ) {
            keys[static_cast<std::size_t>(key)] = pressed;
        }
    };


    enum class ModuleCommand
    {
        None,
        Start,
        Stop
    };
}
