#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ui/SurvivalHud.h"
#include "input/ApplicationInput.h"


namespace
{
    void require( bool value, const char* reason ) {
        if (!value)
            throw std::runtime_error(reason);
    }

    std::vector<int> gaugeWidths( const ve::UIFrameData& ui ) {
        std::vector<int> widths;
        for (const auto& rectangle : ui.overlayRectangles) {
            if (rectangle.bounds.height == 6)
                widths.push_back(rectangle.bounds.width);
        }
        return widths;
    }
}


int main() {
    try {
        ve::PlayerState player;
        player.initialize(ve::Vec3{});
        ve::UIFrameData ui;
        ui.hotbarBounds = { 100, 400, 456, 48 };
        ve::SurvivalHud::append(ui, player);
        require(ui.hotbarOverlay.lines.empty() && ui.overlayRectangles.empty(),
                "Creative must not display survival meters");
        player.setMode(ve::GameMode::Survival);
        ve::SurvivalHud::append(ui, player);
        const auto fullWidths = gaugeWidths(ui);
        require(fullWidths.size() == 3 && ui.hotbarOverlay.lines.size() == 1,
                "Health/hunger/stamina gauges and food control missing");
        for (const auto& rectangle : ui.overlayRectangles)
            require(rectangle.bounds.y + rectangle.bounds.height < ui.hotbarBounds.y,
                    "Survival meters must sit above the hotbar");

        player.health = player.stats.maxHealth / 2.0f;
        player.hunger = 0.0f;
        ve::UIFrameData depletedUi;
        depletedUi.hotbarBounds = ui.hotbarBounds;
        ve::SurvivalHud::append(depletedUi, player);
        const auto depletedWidths = gaugeWidths(depletedUi);
        require(depletedWidths.size() == 2 && (fullWidths[0] + 1) / 2 == depletedWidths[0] &&
                fullWidths[2] == depletedWidths[1], "Gauge fill must follow each survival stat");

        player.health = 0.0f;
        player.alive = false;
        ve::UIFrameData deadUi;
        ve::SurvivalHud::append(deadUi, player);
        require(deadUi.hotbarOverlay.lines.back().find("RESPAWN") != std::string::npos,
                "Death HUD must show respawn control");

        ve::ApplicationInput input;
        ve::InputSnapshot snapshot;
        snapshot.consumeFood = true;
        require(input.process(snapshot, true).consumeFood, "F rising edge missing");
        require(!input.process(snapshot, true).consumeFood, "Holding F repeats food action");
        snapshot.consumeFood = false;
        input.process(snapshot, true);
        snapshot.consumeFood = true;
        require(!input.process(snapshot, false, true).consumeFood,
                "Inventory UI must consume food input");
        snapshot.consumeFood = false;
        input.process(snapshot, true);
        snapshot.consumeFood = true;
        require(input.process(snapshot, true).consumeFood, "F re-arm failed");
        std::cout << "[PASS] Survival HUD, death HUD, food input focus and edge\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
}
