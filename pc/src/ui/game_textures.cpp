#include "cr/ui/game_textures.hpp"

#include "rainfall/render/gx_internal/texture.h"

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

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
                    Rainfall::decodePalette_IA8(source, palette.data(), timg->numColors);
                    break;
                case GX_TL_RGB565:
                    Rainfall::decodePalette_RGB565(source, palette.data(), timg->numColors);
                    break;
                default:
                    Rainfall::decodePalette_RGB5A3(source, palette.data(), timg->numColors);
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

    std::vector<std::uint8_t> encodePng(const Image &image) {
        std::vector<std::uint8_t> png;
        if (image.rgba.empty())
            return png;

        stbi_write_png_to_func(&appendBytes, &png, image.width, image.height, 4, image.rgba.data(), image.width * 4);
        return png;
    }
}
