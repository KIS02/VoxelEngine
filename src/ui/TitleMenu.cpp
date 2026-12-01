#include "ui/TitleMenu.h"

#include <algorithm>
#include <array>
#include <string>

#include "ui/HudDrawing.h"
#include "voxel/streaming/ChunkWindowPlanner.h"

namespace ve
{
    namespace
    {
        constexpr int Rows = 3;
        constexpr int OptionsRows = 7;
        constexpr int ButtonGap = 8;
        constexpr Color32 Ink = makeColor(249, 242, 218);
        constexpr Color32 Accent = makeColor(251, 210, 132);
        constexpr Color32 Shadow = makeColor(17, 23, 35);

        void drawBackdrop( std::vector<OverlayRectangle>& hud, int width, int height ) {
            hud.push_back({ { 0, 0, width, height }, makeColor(22, 33, 53) });
            const int horizon = height * 3 / 5;
            hud.push_back({ { 0, horizon / 2, width, height - horizon / 2 }, makeColor(30, 45, 66) });
            hud.push_back({ { 0, horizon, width, height - horizon }, makeColor(42, 62, 77) });

            const int pixel = std::max(1, std::min(width, height) / 120);
            constexpr std::array stars{
                std::array{ 8, 13 }, std::array{ 17, 24 }, std::array{ 23, 8 }, std::array{ 33, 18 },
                std::array{ 47, 9 }, std::array{ 57, 23 }, std::array{ 65, 12 }, std::array{ 72, 29 },
                std::array{ 80, 9 }, std::array{ 92, 26 }, std::array{ 97, 14 }, std::array{ 10, 39 }
            };
            for (const auto& [x, y] : stars)
                hud.push_back({ { width * x / 100, height * y / 100, pixel, pixel }, makeColor(163, 184, 185) });

            const int moonX = width * 84 / 100;
            const int moonY = height / 9;
            hud.push_back({ { moonX, moonY, pixel * 6, pixel * 8 }, makeColor(203, 166, 113) });
            hud.push_back({ { moonX - pixel, moonY + pixel, pixel * 8, pixel * 6 }, makeColor(203, 166, 113) });
            hud.push_back({ { moonX, moonY, pixel * 5, pixel * 6 }, makeColor(241, 205, 138) });

            constexpr std::array ridge{ 36, 40, 40, 29, 25, 24, 27, 32, 30, 24, 19, 21, 28, 31, 40, 44 };
            constexpr std::array ground{ 24, 24, 22, 22, 16, 14, 14, 16, 12, 12, 16, 20, 20, 23, 26, 26 };
            for (int column = 0; column < static_cast<int>(ridge.size()); ++column) {
                const int left = width * column / static_cast<int>(ridge.size());
                const int right = width * (column + 1) / static_cast<int>(ridge.size());
                const int distantHeight = height * ridge[column] / 100;
                const int groundHeight = height * ground[column] / 100;
                hud.push_back({ { left, height - distantHeight, right - left, distantHeight },
                                makeColor(33, 57, 64) });
                hud.push_back({ { left, height - groundHeight, right - left, groundHeight },
                                makeColor(32, 42, 49) });
                hud.push_back({ { left, height - groundHeight, right - left, pixel },
                                makeColor(65, 101, 83) });
            }
        }

        void drawCentered( std::vector<OverlayRectangle>& hud, int width, int y, std::string_view label,
                           Color32 color, int scale = 1 ) {
            const int x = (width - HudDrawing::textWidth(label, scale)) / 2;
            HudDrawing::text(hud, x, y, label, color, scale);
        }

        int steppedValue( int value, int low, int high, int step ) {
            if (value + step > high)
                return low;
            if (value + step < low)
                return high;
            return value + step;
        }
    }

    ScreenRect TitleMenu::buttonBounds( int width, int height, int row, int rows ) {
        const bool options = rows == OptionsRows;
        const int buttonWidth = std::max(0, std::min(options ? 384 : 344, width - 32));
        const int buttonHeight = options ? std::clamp(height / 12, 15, 34)
                                         : std::clamp(height / 13, 24, 42);
        const int gap = options ? 5 : ButtonGap;
        const int step = buttonHeight + gap;
        const int firstY = height * 58 / 100 - (rows * step - gap) / 2;
        return { (width - buttonWidth) / 2, firstY + row * step, buttonWidth, buttonHeight };
    }

    int TitleMenu::rowCount() const {
        return screen_ == Screen::Options ? OptionsRows : Rows;
    }

    void TitleMenu::adjustOption( int direction ) {
        switch (focusedRow_) {
            case 0: options_.fieldOfView = steppedValue(options_.fieldOfView, 50, 100, direction * 5); break;
            case 1: options_.mouseSensitivity = steppedValue(options_.mouseSensitivity, 25, 200, direction * 25); break;
            case 2: options_.chunkRadius = steppedValue(options_.chunkRadius, 1, MaxChunkStreamingRadius, direction); break;
            case 3: options_.textureSet = static_cast<unsigned char>(steppedValue(options_.textureSet, 0, 2, direction)); break;
            case 4:
                options_.projection = options_.projection == Camera::ProjectionMode::Perspective
                    ? Camera::ProjectionMode::Orthographic : Camera::ProjectionMode::Perspective;
                break;
            case 5:
                options_.shading = options_.shading == ShadingModel::BlinnPhong
                    ? ShadingModel::Pbr : ShadingModel::BlinnPhong;
                break;
            default: break;
        }
    }

    MenuCommand TitleMenu::activate() {
        if (screen_ == Screen::Title) {
            if (focusedRow_ == 0) {
                if (paused_)
                    return MenuCommand::Resume;
                screen_ = Screen::Loading;
                return MenuCommand::StartGame;
            }
            if (focusedRow_ == 2)
                return paused_ ? MenuCommand::SaveAndQuit : MenuCommand::Quit;

            screen_ = Screen::Options;
            focusedRow_ = 0;
        } else if (focusedRow_ == OptionsRows - 1) {
            screen_ = Screen::Title;
            focusedRow_ = 1;
        } else {
            adjustOption(1);
        }
        return MenuCommand::None;
    }

    MenuCommand TitleMenu::update( const MenuInput& input, int width, int height ) {
        if (screen_ == Screen::Loading)
            return MenuCommand::None;

        int hovered = -1;
        const int rows = rowCount();
        for (int row = 0; row < rows; ++row) {
            const auto [x, y, w, h] = buttonBounds(width, height, row, rows);
            if (w >= 120 && input.pointerX >= x && input.pointerX < x + w &&
                input.pointerY >= y && input.pointerY < y + h) {
                hovered = row;
                break;
            }
        }
        if (hovered >= 0 && (input.pointerX != previous_.pointerX || input.pointerY != previous_.pointerY))
            focusedRow_ = hovered;

        if (input.click && !previous_.click)
            pressedRow_ = hovered;
        const bool clicked = !input.click && previous_.click && hovered >= 0 && hovered == pressedRow_;
        if (!input.click)
            pressedRow_ = -1;
        if (input.up && !previous_.up)
            focusedRow_ = (focusedRow_ + rows - 1) % rows;
        if (input.down && !previous_.down)
            focusedRow_ = (focusedRow_ + 1) % rows;
        if (screen_ == Screen::Options) {
            if (input.left && !previous_.left)
                adjustOption(-1);
            if (input.right && !previous_.right)
                adjustOption(1);
        }

        const bool back = input.escape && !previous_.escape;
        const bool enter = input.enter && !previous_.enter;
        previous_ = input;
        if (back) {
            if (screen_ == Screen::Title)
                return paused_ ? MenuCommand::Resume : MenuCommand::Quit;
            screen_ = Screen::Title;
            focusedRow_ = 1;
            return MenuCommand::None;
        }
        if (clicked)
            focusedRow_ = hovered;
        return clicked || enter ? activate() : MenuCommand::None;
    }

    void TitleMenu::append( UIFrameData& ui, int width, int height ) const {
        auto& hud = ui.overlayRectangles;
        if (paused_)
            hud.push_back({ { 0, 0, width, height }, makeColor(14, 19, 28, 155) });
        else
            drawBackdrop(hud, width, height);

        const int rows = rowCount();
        const auto first = buttonBounds(width, height, 0, rows);
        const std::string_view title = screen_ == Screen::Options ? "OPTIONS"
            : paused_ ? "GAME PAUSED" : "VOXEL ENGINE";
        const int titleScale = std::clamp(std::min((width - 24) / HudDrawing::textWidth(title),
                                                  (first.y - 25) / OverlayFontMetrics::GlyphPixelHeight), 1, 4);
        const int titleY = std::max(4, first.y - titleScale * OverlayFontMetrics::GlyphPixelHeight - 30);
        drawCentered(hud, width, titleY + titleScale, title, Shadow, titleScale);
        drawCentered(hud, width, titleY, title, Ink, titleScale);

        if (screen_ == Screen::Loading) {
            drawCentered(hud, width, height * 58 / 100, "LOADING WORLD", Ink);
            return;
        }
        if (first.width < 120)
            return;

        const bool options = screen_ == Screen::Options;
        const bool compact = first.width < 260;
        const std::array<std::string_view, Rows> labels{
            paused_ ? "RESUME" : "SINGLE PLAY", "OPTIONS",
            paused_ ? (compact ? "SAVE / QUIT" : "SAVE AND QUIT TO TITLE") : "QUIT"
        };
        const std::array<std::string_view, OptionsRows> optionLabels{
            compact ? "FOV" : "FIELD OF VIEW", compact ? "MOUSE" : "MOUSE SENSITIVITY",
            compact ? "DIST" : "CHUNK DISTANCE", compact ? "TEX" : "TEXTURE SET",
            compact ? "VIEW" : "PROJECTION", compact ? "LIT" : "SHADING", "BACK"
        };
        const bool orthographic = options_.projection == Camera::ProjectionMode::Orthographic;
        const std::array<std::string, OptionsRows - 1> values{
            std::to_string(options_.fieldOfView), std::to_string(options_.mouseSensitivity) + "%",
            std::to_string(options_.chunkRadius) + (compact ? "" : " CHUNKS"),
            options_.textureSet == 0 ? (compact ? "BASE" : "DEFAULT") : "SET " + std::to_string(options_.textureSet),
            compact ? (orthographic ? "ORTHO" : "PERSP") : (orthographic ? "ORTHOGRAPHIC" : "PERSPECTIVE"),
            options_.shading == ShadingModel::Pbr ? "PBR" : (compact ? "BLINN" : "BLINN-PHONG")
        };
        for (int row = 0; row < rows; ++row) {
            const auto [x, y, w, h] = buttonBounds(width, height, row, rows);
            const bool selected = row == focusedRow_;
            hud.push_back({ { x, y + 3, w, h }, Shadow });
            hud.push_back({ { x, y, w, h }, selected ? Accent : makeColor(99, 119, 125) });
            hud.push_back({ { x + 2, y + 2, w - 4, h - 4 },
                            selected ? makeColor(55, 68, 69) : makeColor(35, 47, 59) });

            const int textY = y + (h - OverlayFontMetrics::GlyphPixelHeight) / 2;
            if (options && row < OptionsRows - 1) {
                HudDrawing::text(hud, x + 12, textY, optionLabels[row], Ink);
                HudDrawing::text(hud, x + w - 12 - HudDrawing::textWidth(values[row]), textY, values[row], Accent);
            } else {
                drawCentered(hud, width, textY, options ? optionLabels[row] : labels[row], Ink);
            }
        }
        if (saveError_ && !options) {
            const auto last = buttonBounds(width, height, Rows - 1);
            drawCentered(hud, width, last.y + last.height + 16,
                         compact ? "SAVE FAILED" : "SAVE FAILED - TRY AGAIN", makeColor(255, 155, 137));
        }
    }
}
