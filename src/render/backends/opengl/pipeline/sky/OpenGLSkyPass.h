#pragma once

#include "render/backends/opengl/Shader.h"
#include "render/sky/AtmosphereSky.h"

namespace ve
{
    class OpenGLSkyPass {
        private:
            Shader shader_;
            GLuint texture_ = 0;
            GLuint vao_ = 0;
            std::shared_ptr<const SkyLut> uploaded_;

        public:
            ~OpenGLSkyPass();
            void draw( const SkyView& sky, bool hdr );
    };
}
