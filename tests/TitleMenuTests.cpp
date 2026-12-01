#include <iostream>
#include <stdexcept>

#include "ui/TitleMenu.h"

namespace
{
    void require( bool condition, const char* message ) {
        if (!condition)
            throw std::runtime_error(message);
    }
}

int main() {
    try {
        constexpr int Width = 400;
        constexpr int Height = 300;
        ve::TitleMenu menu;
        const auto options = ve::TitleMenu::buttonBounds(Width, Height, 1);
        const auto play = ve::TitleMenu::buttonBounds(Width, Height, 0);
        require(options.y >= play.y + play.height, "Menu hit targets overlap");
        menu.update({ .pointerX = options.x + 2, .pointerY = options.y + 2, .click = true }, Width, Height);
        require(menu.update({ .pointerX = options.x + 2, .pointerY = options.y + 2 }, Width, Height) ==
                    ve::MenuCommand::None, "Options click must not start the game");

        menu.update({ .right = true }, Width, Height);
        menu.update({ .right = true }, Width, Height);
        require(menu.options().fieldOfView == 65, "One key press changes field of view once");
        menu.update({ .down = true }, Width, Height);
        menu.update({ .left = true }, Width, Height);
        require(menu.options().mouseSensitivity == 75, "Sensitivity is independently adjustable");
        require(menu.update({ .escape = true }, Width, Height) == ve::MenuCommand::None,
                "Escape returns from options without quitting");

        menu.update({ .pointerX = play.x + 2, .pointerY = play.y + 2, .click = true }, Width, Height);
        require(menu.update({ .pointerX = options.x + 2, .pointerY = options.y + 2 }, Width, Height) ==
                    ve::MenuCommand::None, "Dragging across buttons must not activate them");
        menu.update({ .up = true }, Width, Height);
        require(menu.update({ .enter = true }, Width, Height) == ve::MenuCommand::StartGame,
                "Keyboard activation must begin single player");
        require(menu.options().fieldOfView == 65 && menu.options().mouseSensitivity == 75,
                "Start command must preserve selected options");

        ve::UIFrameData loading;
        menu.append(loading, Width, Height);
        require(!loading.overlayRectangles.empty(), "Start command provides a loading screen");
        ve::TitleMenu quitMenu;
        require(quitMenu.update({ .up = true }, Width, Height) == ve::MenuCommand::None &&
                quitMenu.update({ .enter = true }, Width, Height) == ve::MenuCommand::Quit,
                "Quit is reachable by keyboard");

        ve::TitleMenu pauseMenu(ve::MenuOptions{ 65, 75 }, true);
        require(pauseMenu.update({ .escape = true }, Width, Height) == ve::MenuCommand::None,
                "Holding the opening Escape must not immediately resume");
        pauseMenu.update({ .down = true }, Width, Height);
        pauseMenu.update({ .enter = true }, Width, Height);
        require(pauseMenu.update({ .escape = true }, Width, Height) == ve::MenuCommand::None,
                "Escape returns from pause options to the pause menu");
        pauseMenu.update({}, Width, Height);
        require(pauseMenu.update({ .escape = true }, Width, Height) == ve::MenuCommand::Resume,
                "Escape resumes from the pause menu");

        ve::TitleMenu saveMenu({}, true);
        saveMenu.update({ .up = true }, Width, Height);
        require(saveMenu.update({ .enter = true }, Width, Height) == ve::MenuCommand::SaveAndQuit,
                "Pause menu saves and returns to title");
        std::cout << "[PASS] Title menu, options, click targets and keyboard navigation\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
