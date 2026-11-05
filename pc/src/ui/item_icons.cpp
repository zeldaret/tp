#include "cr/ui/item_icons.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "d/d_item_data.h"
#include "m_Do/m_Do_ext.h"
#include "rainfall/render/gx_internal/texture.h"

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <string>
#include <unordered_map>

namespace cr::ui::itemIcons {
    namespace {
        constexpr const char *kArchivePath = "/res/Layout/itemicon.arc";

        struct IconItem {
            std::string_view name;
            u8 item;
        };

        constexpr IconItem kIcons[] = {
            {"woodenSword", dItemNo_WOOD_STICK_e},
            {"ordonSword", dItemNo_SWORD_e},
            {"masterSword", dItemNo_MASTER_SWORD_e},
            {"lightSword", dItemNo_LIGHT_SWORD_e},
            {"woodenShield", dItemNo_WOOD_SHIELD_e},
            {"ordonShield", dItemNo_SHIELD_e},
            {"hylianShield", dItemNo_HYLIA_SHIELD_e},
            {"heroClothes", dItemNo_WEAR_KOKIRI_e},
            {"zoraArmor", dItemNo_WEAR_ZORA_e},
            {"magicArmor", dItemNo_ARMOR_e},
            {"mirrorShard", dItemNo_MIRROR_PIECE_2_e},
            {"poeSoul", dItemNo_POU_SPIRIT_e},
            {"heartPiece", dItemNo_KAKERA_HEART_e},
        };

        std::unordered_map<std::string, std::vector<std::uint8_t>> icons;
        bool loaded = false;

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

        std::vector<std::uint8_t> encodeIcon(const ResTIMG *timg) {
            const auto *base = reinterpret_cast<const u8 *>(timg);
            const u8 *pixels = base + (timg->imageOffset != 0 ? timg->imageOffset : sizeof(ResTIMG));
            const std::vector<u8> palette = decodePalette(timg);

            std::vector<u8> rgba(static_cast<size_t>(timg->width) * timg->height * 4);
            if (!Rainfall::decodeTexture(pixels, rgba.data(), timg->width, timg->height, timg->format,
                                         palette.empty() ? nullptr : palette.data(), timg->colorFormat,
                                         timg->numColors))
                return {};

            std::vector<std::uint8_t> png;
            stbi_write_png_to_func(&appendBytes, &png, timg->width, timg->height, 4, rgba.data(), timg->width * 4);
            return png;
        }

        bool loadIcons() {
            JKRHeap *heap = mDoExt_getArchiveHeap();
            if (!heap)
                return false;

            JKRArchive *archive =
                JKRArchive::mount(kArchivePath, JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_TAIL);
            if (!archive) {
                LOG_WARN("Could not mount {}", kArchivePath);
                return false;
            }

            for (const IconItem &icon: kIcons) {
                const s16 index = dItem_data::getTexture(icon.item);
                if (index < 0)
                    continue;

                const auto *timg = static_cast<const ResTIMG *>(archive->getIdxResource(index));
                if (!timg)
                    continue;

                std::vector<std::uint8_t> png = encodeIcon(timg);
                if (!png.empty())
                    icons.emplace(icon.name, std::move(png));
            }

            archive->unmount();
            LOG_INFO("Loaded {} item icons from {}", icons.size(), kArchivePath);
            return true;
        }
    }

    bool read(std::string_view name, std::vector<std::uint8_t> &png) {
        if (!loaded)
            loaded = loadIcons();

        const auto icon = icons.find(std::string(name));
        if (icon == icons.end())
            return false;

        png = icon->second;
        return true;
    }
}
