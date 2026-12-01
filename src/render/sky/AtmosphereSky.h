#pragma once

#include <array>
#include <future>
#include <memory>

#include "math/LinearRGB.h"
#include "math/Vec3.h"

namespace ve
{
    struct SkyLut
    {
        static constexpr int Width = 128;
        static constexpr int Height = 64;
        Vec3 sunDirection{};
        Vec3 sunAzimuth{};
        LinearRGB sunTransmittance{};
        std::array<LinearRGB, Width * Height> radiance{};

        static std::shared_ptr<const SkyLut> bake( const Vec3& sunDirection );
        LinearRGB sample( const Vec3& viewRay ) const;
    };

    struct SkyView
    {
        std::shared_ptr<const SkyLut> lut;
        Vec3 forward{};
        Vec3 right{};
        Vec3 up{};
    };

    class AtmosphereSky {
        private:
            std::shared_ptr<const SkyLut> ready_;
            std::future<std::shared_ptr<const SkyLut>> pending_;

        public:
            void update( const Vec3& sunDirection );
            const std::shared_ptr<const SkyLut>& lut() const { return ready_; }
    };
}
