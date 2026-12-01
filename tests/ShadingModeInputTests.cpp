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

        click(5);
        if (menu.options().shading != ve::ShadingModel::Pbr)
            throw std::runtime_error("Shading row did not select PBR");
        click(4);
        if (menu.options().projection != ve::Camera::ProjectionMode::Orthographic ||
            menu.options().shading != ve::ShadingModel::Pbr)
            throw std::runtime_error("Projection row must change independently of shading");
        click(5);
        if (menu.options().shading != ve::ShadingModel::BlinnPhong)
            throw std::runtime_error("Shading row did not return to Blinn-Phong");

        std::cout << "[PASS] Display options menu input\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
