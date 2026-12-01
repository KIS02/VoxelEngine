#include <iostream>
#include <stdexcept>

#include "ui/TitleMenu.h"

int main() {
    try {
        constexpr int Width = 400;
        constexpr int Height = 300;
        ve::TitleMenu menu;
        menu.update({ .down = true }, Width, Height);
        menu.update({ .enter = true }, Width, Height);
        const auto click = [&]( int row ) {
            const auto bounds = ve::TitleMenu::buttonBounds(Width, Height, row, 7);
            const int x = bounds.x + bounds.width / 2;
            const int y = bounds.y + bounds.height / 2;
            menu.update({ .pointerX = x, .pointerY = y, .click = true }, Width, Height);
            menu.update({ .pointerX = x, .pointerY = y }, Width, Height);
        };

        for (unsigned char index : { 1, 2, 0 }) {
            click(3);
            if (menu.options().textureSet != index)
                throw std::runtime_error("Texture set selection did not cycle");
        }
        click(2);
        if (menu.options().chunkRadius != 2 || menu.options().textureSet != 0)
            throw std::runtime_error("Chunk distance must change independently of the texture set");
        menu.update({ .left = true }, Width, Height);
        if (menu.options().chunkRadius != 1)
            throw std::runtime_error("Left arrow did not reduce chunk distance");

        std::cout << "[PASS] Display options menu input\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
