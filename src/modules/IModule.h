#pragma once

#include "modules/ModuleInput.h"
#include "render/frame/RenderFrame.h"


namespace ve
{
    class IModule {
        public:
            virtual ~IModule() = default;

            virtual ModuleCommand processInput( const ModuleInput& input ) {
                (void)input;
                return ModuleCommand::None;
            }

            virtual void start() = 0;
            virtual void stop() = 0;
            virtual bool running() const = 0;
            virtual bool pausesScene() const = 0;
            virtual void update( float deltaTime ) = 0;
            virtual void processFrame( RenderFrame& frame, int width, int height ) = 0;
    };
}
