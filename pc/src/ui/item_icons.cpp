#include "cr/ui/item_icons.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "cr/ui/game_textures.hpp"
#include "d/d_item_data.h"
#include "m_Do/m_Do_ext.h"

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

                std::vector<std::uint8_t> png = gameTextures::encodePng(gameTextures::decode(timg));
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
