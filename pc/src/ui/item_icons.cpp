#include "cr/ui/item_icons.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "cr/ui/game_textures.hpp"
#include "d/d_item_data.h"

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

        const IconItem *findIcon(std::string_view name) {
            for (const IconItem &icon: kIcons) {
                if (icon.name == name)
                    return &icon;
            }
            return nullptr;
        }

        std::vector<std::uint8_t> encodeIcon(JKRArchive &archive, std::string_view name) {
            const IconItem *icon = findIcon(name);
            if (!icon) {
                LOG_WARN("Unknown item icon {}", name);
                return {};
            }

            const s16 index = dItem_data::getTexture(icon->item);
            if (index < 0)
                return {};

            const auto *timg = static_cast<const ResTIMG *>(archive.getIdxResource(index));
            if (!timg)
                return {};

            return gameTextures::encodePng(gameTextures::decode(timg));
        }
    }

    std::vector<gameImages::BuiltImage> build(JKRHeap *heap, const std::vector<std::string> &names) {
        std::vector<gameImages::BuiltImage> built;
        JKRArchive *archive =
            JKRArchive::mount(kArchivePath, JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_TAIL);
        if (!archive) {
            LOG_WARN("Could not mount {}", kArchivePath);
            return built;
        }

        for (const std::string &name: names)
            built.push_back({name, encodeIcon(*archive, name)});

        archive->unmount();
        return built;
    }
}
