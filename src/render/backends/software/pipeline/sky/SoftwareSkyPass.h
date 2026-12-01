#pragma once

#include <variant>

#include "render/backends/software/FrameBuffer.h"
#include "render/backends/software/resources/HdrColorBuffer.h"
#include "render/sky/AtmosphereSky.h"

namespace ve
{
    class SoftwareSkyPass {
        private:
            std::variant<std::monostate, FrameBuffer, HdrColorBuffer> cached_;
            SkyView cachedView_{};

            template<typename Target, typename Convert>
            void drawCached( Target& target, const SkyView& sky, Convert&& convert );

        public:
            void draw( FrameBuffer& target, const SkyView& sky );
            void draw( HdrColorBuffer& target, const SkyView& sky );
    };
}
