#include "cr/ui/game_textures.hpp"

#include "rainfall/render/gx_internal/texture.h"

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <algorithm>

namespace cr::ui::gameTextures {
    namespace {
        void appendBytes(void *context, void *data, int size) {
            auto *png = static_cast<std::vector<std::uint8_t> *>(context);
            const auto *bytes = static_cast<const std::uint8_t *>(data);
            png->insert(png->end(), bytes, bytes + size);
        }

        std::vector<u8> decodePalette(const ResTIMG *timg) {
            std::vector<u8> palette;
            if (!timg->indexTexture || timg->numColors == 0)
                return palette;

            const u8 *source = reinterpret_cast<const u8 *>(timg) + timg->paletteOffset;
            palette.resize(static_cast<size_t>(timg->numColors) * 4);
            switch (timg->colorFormat) {
                case GX_TL_IA8:
                    Rainfall::decodePaletteIA8(source, palette.data(), timg->numColors);
                    break;
                case GX_TL_RGB565:
                    Rainfall::decodePaletteRGB565(source, palette.data(), timg->numColors);
                    break;
                default:
                    Rainfall::decodePaletteRGB5A3(source, palette.data(), timg->numColors);
                    break;
            }
            return palette;
        }
    }

    Image decode(const ResTIMG *timg) {
        if (!timg)
            return {};

        const auto *base = reinterpret_cast<const u8 *>(timg);
        const u8 *pixels = base + (timg->imageOffset != 0 ? timg->imageOffset : sizeof(ResTIMG));
        const std::vector<u8> palette = decodePalette(timg);

        Image image{timg->width, timg->height, {}};
        image.rgba.resize(static_cast<size_t>(image.width) * image.height * 4);
        if (!Rainfall::decodeTexture(pixels, image.rgba.data(), timg->width, timg->height, timg->format,
                                     palette.empty() ? nullptr : palette.data(), timg->colorFormat, timg->numColors))
            return {};

        return image;
    }

    Image shrink(const Image &image, int maxWidth) {
        if (image.width <= maxWidth)
            return image;

        const int width = maxWidth;
        const int height = std::max(1, image.height * width / image.width);
        Image smaller{width, height, std::vector<std::uint8_t>(static_cast<size_t>(width) * height * 4)};

        for (int row = 0; row < height; ++row) {
            const int top = row * image.height / height;
            const int bottom = std::max(top + 1, (row + 1) * image.height / height);
            for (int column = 0; column < width; ++column) {
                const int left = column * image.width / width;
                const int right = std::max(left + 1, (column + 1) * image.width / width);
                unsigned sums[4] = {};
                for (int sourceRow = top; sourceRow < bottom; ++sourceRow) {
                    for (int sourceColumn = left; sourceColumn < right; ++sourceColumn) {
                        const std::uint8_t *pixel = &image.rgba[(static_cast<size_t>(sourceRow) * image.width + sourceColumn) * 4];
                        for (int channel = 0; channel < 4; ++channel)
                            sums[channel] += pixel[channel];
                    }
                }

                const unsigned count = static_cast<unsigned>((bottom - top) * (right - left));
                std::uint8_t *out = &smaller.rgba[(static_cast<size_t>(row) * width + column) * 4];
                for (int channel = 0; channel < 4; ++channel)
                    out[channel] = static_cast<std::uint8_t>(sums[channel] / count);
            }
        }
        return smaller;
    }

    std::vector<std::uint8_t> encodePng(const Image &image) {
        std::vector<std::uint8_t> png;
        if (image.rgba.empty())
            return png;

        stbi_write_png_to_func(&appendBytes, &png, image.width, image.height, 4, image.rgba.data(), image.width * 4);
        return png;
    }
}
