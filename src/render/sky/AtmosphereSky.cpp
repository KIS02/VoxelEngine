#include "render/sky/AtmosphereSky.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>

namespace ve
{
    namespace
    {
        constexpr double Ground = 6360.0;
        constexpr double Top = 6460.0;
        constexpr double Eye = Ground + 0.08;
        constexpr double Pi = std::numbers::pi_v<double>;
        constexpr LinearRGB Rayleigh{ 0.005802f, 0.013558f, 0.033100f };
        constexpr float MieScatter = 0.003996f;
        constexpr float MieExtinction = 0.004440f;

        struct OpticalDepth
        {
            double rayleigh = 0.0;
            double mie = 0.0;
        };

        double altitudeAt( double radius, double cosine, double t ) {
            return std::max(0.0, std::sqrt(radius * radius + t * (t + 2.0 * radius * cosine)) - Ground);
        }

        double distanceToTop( double radius, double cosine ) {
            const double projected = radius * cosine;
            return -projected + std::sqrt(projected * projected + Top * Top - radius * radius);
        }

        OpticalDepth density( double altitude ) {
            return { std::exp(-altitude / 8.0), std::exp(-altitude / 1.2) };
        }

        OpticalDepth sunlightDepth( double radius, double cosine ) {
            constexpr int Samples = 8;
            const double segment = distanceToTop(radius, cosine) / (Samples * Samples);
            OpticalDepth optical;
            for (int i = 0; i < Samples; ++i) {
                const double step = segment * (2 * i + 1);
                const double midpoint = segment * i * i + step * 0.5;
                const auto local = density(altitudeAt(radius, cosine, midpoint));
                optical.rayleigh += local.rayleigh * step;
                optical.mie += local.mie * step;
            }
            return optical;
        }

        LinearRGB transmittance( const OpticalDepth& optical ) {
            const auto channel = [&]( float coefficient ) {
                return static_cast<float>(std::exp(-coefficient * optical.rayleigh - MieExtinction * optical.mie));
            };
            return { channel(Rayleigh.r), channel(Rayleigh.g), channel(Rayleigh.b) };
        }

        LinearRGB radiance( double viewUp, double sunUp, double angleCosine ) {
            constexpr int Samples = 16;
            constexpr double Anisotropy = 0.76;
            const double rayleighPhase = 3.0 * (1.0 + angleCosine * angleCosine) / (16.0 * Pi);
            const double denominator = 1.0 + Anisotropy * Anisotropy - 2.0 * Anisotropy * angleCosine;
            const double miePhase = (1.0 - Anisotropy * Anisotropy) /
                                    (4.0 * Pi * denominator * std::sqrt(denominator));
            const double segment = distanceToTop(Eye, viewUp) / (Samples * Samples);
            OpticalDepth viewDepth;
            LinearRGB sky{ 0.0015f, 0.0024f, 0.006f };
            for (int i = 0; i < Samples; ++i) {
                const double step = segment * (2 * i + 1);
                const double midpoint = segment * i * i + step * 0.5;
                const double altitude = altitudeAt(Eye, viewUp, midpoint);
                const double radius = Ground + altitude;
                const auto local = density(altitude);
                const double rayleighStep = local.rayleigh * step;
                const double mieStep = local.mie * step;
                const double sunProjection = Eye * sunUp + midpoint * angleCosine;
                if (sunProjection >= 0.0 || sunProjection * sunProjection < radius * radius - Ground * Ground) {
                    const auto sunDepth = sunlightDepth(radius, std::clamp(sunProjection / radius, -1.0, 1.0));
                    const auto attenuation = transmittance({
                        viewDepth.rayleigh + rayleighStep * 0.5 + sunDepth.rayleigh,
                        viewDepth.mie + mieStep * 0.5 + sunDepth.mie
                    });
                    const auto rayleighSource = Rayleigh * static_cast<float>(rayleighStep * rayleighPhase);
                    const auto mieSource = static_cast<float>(mieStep * miePhase * MieScatter);
                    sky = sky + attenuation * (rayleighSource + LinearRGB{ mieSource, mieSource, mieSource }) * 18.0f;
                }
                viewDepth.rayleigh += rayleighStep;
                viewDepth.mie += mieStep;
            }
            return sky;
        }
    }

    std::shared_ptr<const SkyLut> SkyLut::bake( const Vec3& direction ) {
        auto result = std::make_shared<SkyLut>();
        result->sunDirection = direction.normalized();
        const Vec3 flat{ result->sunDirection.x, 0.0f, result->sunDirection.z };
        result->sunAzimuth = flat.lengthSquared() > 1.0e-12f
            ? flat.normalized() : Vec3{ 1.0f, 0.0f, 0.0f };
        const double sunUp = std::clamp(static_cast<double>(result->sunDirection.y), -1.0, 1.0);
        if (sunUp > 0.0)
            result->sunTransmittance = transmittance(sunlightDepth(Ground, sunUp));
        const double sunFlat = std::sqrt(1.0 - sunUp * sunUp);
        for (int y = 0; y < Height; ++y) {
            const double viewUp = static_cast<double>(y) / (Height - 1);
            const double viewFlat = std::sqrt(1.0 - viewUp * viewUp);
            for (int x = 0; x < Width; ++x) {
                const double azimuth = static_cast<double>(x) / (Width - 1);
                const double relativeCosine = 1.0 - 2.0 * azimuth * azimuth;
                const double cosine = std::clamp(viewUp * sunUp + viewFlat * sunFlat * relativeCosine, -1.0, 1.0);
                result->radiance[y * Width + x] = ve::radiance(viewUp, sunUp, cosine);
            }
        }
        return result;
    }

    LinearRGB SkyLut::sample( const Vec3& viewRay ) const {
        const Vec3 flat{ viewRay.x, 0.0f, viewRay.z };
        const float horizontal = flat.lengthSquared();
        const float cosine = horizontal > 1.0e-12f
            ? std::clamp(dot(flat, sunAzimuth) / std::sqrt(horizontal), -1.0f, 1.0f) : 1.0f;
        // Half-angle sine gives denser samples near the forward Mie lobe.
        const float x = std::sqrt(0.5f * (1.0f - cosine)) * (Width - 1);
        const float y = std::clamp(viewRay.y / std::sqrt(horizontal + viewRay.y * viewRay.y), 0.0f, 1.0f) *
                        (Height - 1);
        const int x0 = std::min(static_cast<int>(x), Width - 2);
        const int y0 = std::min(static_cast<int>(y), Height - 2);
        const float tx = x - x0;
        const float ty = y - y0;
        const auto a = radiance[y0 * Width + x0] * (1.0f - tx) + radiance[y0 * Width + x0 + 1] * tx;
        const auto b = radiance[(y0 + 1) * Width + x0] * (1.0f - tx) + radiance[(y0 + 1) * Width + x0 + 1] * tx;
        return a * (1.0f - ty) + b * ty;
    }

    void AtmosphereSky::update( const Vec3& direction ) {
        if (!ready_) {
            ready_ = SkyLut::bake(direction);
            return;
        }
        if (pending_.valid() && pending_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            ready_ = pending_.get();

        // Refresh after half a degree and keep rendering the previous LUT during the bake.
        constexpr float RefreshCosine = 0.9999619f;
        if (!pending_.valid() && dot(ready_->sunDirection, direction) < RefreshCosine)
            pending_ = std::async(std::launch::async, [direction] { return SkyLut::bake(direction); });
    }
}
