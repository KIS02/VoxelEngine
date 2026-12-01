#include "render/backends/software/pipeline/sky/SoftwareSkyPass.h"

#include <algorithm>
#include <array>

#include "render/color/ColorSpace.h"

namespace ve
{
    namespace
    {
        Color32 encodeSky( const LinearRGB& color ) {
            constexpr int Steps = 4096;
            static const auto srgb = [] {
                std::array<std::uint8_t, Steps + 1> values{};
                for (int i = 0; i <= Steps; ++i)
                    values[i] = getRed(encodeSrgb({ static_cast<float>(i) / Steps, 0.0f, 0.0f }));
                return values;
            }();
            const auto channel = []( float linear ) {
                return srgb[static_cast<int>(std::clamp(linear, 0.0f, 1.0f) * Steps + 0.5f)];
            };
            return makeColor(channel(color.r), channel(color.g), channel(color.b));
        }

        bool sameVector( const Vec3& a, const Vec3& b ) {
            return a.x == b.x && a.y == b.y && a.z == b.z;
        }

        template<typename Target, typename Convert>
        void drawSky( Target& target, const SkyView& sky, Convert&& convert ) {
            const int width = target.width();
            const int height = target.height();
            auto* pixels = target.data();

            // The sky is low frequency. Sample the center of each 4x4 tile on the CPU.
            constexpr int TileSize = 4;
            const Vec3 xStep = sky.right * (2.0f / width);
            const Vec3 yStep = sky.up * (2.0f / height);
            const Vec3 first = sky.forward - sky.right + sky.up;
            for (int y = 0; y < height; y += TileSize) {
                const int rows = std::min(TileSize, height - y);
                const Vec3 row = first - yStep * (y + rows * 0.5f);
                for (int x = 0; x < width; x += TileSize) {
                    const int columns = std::min(TileSize, width - x);
                    const auto color = convert(sky.lut->sample(row + xStep * (x + columns * 0.5f)));
                    for (int offset = 0; offset < rows; ++offset)
                        std::fill_n(pixels + (y + offset) * width + x, columns, color);
                }
            }
        }
    }

    template<typename Target, typename Convert>
    void SoftwareSkyPass::drawCached( Target& target, const SkyView& sky, Convert&& convert ) {
        auto* cached = std::get_if<Target>(&cached_);
        if (!cached || cached->width() != target.width() || cached->height() != target.height()) {
            cached = &cached_.emplace<Target>(target.width(), target.height());
            cachedView_ = {};
        }
        if (cachedView_.lut != sky.lut || !sameVector(cachedView_.forward, sky.forward) ||
            !sameVector(cachedView_.right, sky.right) || !sameVector(cachedView_.up, sky.up)) {
            drawSky(*cached, sky, convert);
            cachedView_ = sky;
        }
        std::copy_n(cached->data(), static_cast<std::size_t>(target.width()) * target.height(), target.data());
    }

    void SoftwareSkyPass::draw( FrameBuffer& target, const SkyView& sky ) {
        drawCached(target, sky, encodeSky);
    }

    void SoftwareSkyPass::draw( HdrColorBuffer& target, const SkyView& sky ) {
        drawCached(target, sky, []( const LinearRGB& color ) { return HdrPixel{ color, 255 }; });
    }
}
