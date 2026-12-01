#pragma once

#include "ui/UIFrameData.h"
#include "render/frame/ShadingModel.h"
#include "scene/camera/Camera.h"

namespace ve
{
    enum class MenuCommand { None, StartGame, Quit, Resume, SaveAndQuit };

    struct MenuInput
    {
        int pointerX = -1;
        int pointerY = -1;
        bool click = false;
        bool up = false;
        bool down = false;
        bool left = false;
        bool right = false;
        bool enter = false;
        bool escape = false;
    };

    struct MenuOptions
    {
        int fieldOfView = 60;
        int mouseSensitivity = 100;
        int chunkRadius = 1;
        unsigned char textureSet = 0;
        Camera::ProjectionMode projection = Camera::ProjectionMode::Perspective;
        ShadingModel shading = ShadingModel::BlinnPhong;
    };

    class TitleMenu {
        private:
            enum class Screen { Title, Options, Loading };

            Screen screen_ = Screen::Title;
            int focusedRow_ = 0;
            int pressedRow_ = -1;
            MenuInput previous_{};
            MenuOptions options_{};
            bool paused_ = false;
            bool saveError_ = false;

            void adjustOption( int direction );
            MenuCommand activate();
            int rowCount() const;

        public:
            explicit TitleMenu( MenuOptions options = {}, bool paused = false )
                : previous_{ .escape = paused }, options_(options), paused_(paused) { }

            static ScreenRect buttonBounds( int width, int height, int row, int rows = 3 );
            const MenuOptions& options() const { return options_; }
            void ignoreHeldInput( const MenuInput& input ) { previous_ = input; }
            void showSaveError() { saveError_ = true; }
            MenuCommand update( const MenuInput& input, int width, int height );
            void append( UIFrameData& ui, int width, int height ) const;
    };
}
