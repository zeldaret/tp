#include "cr/mod/texture_pack.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/mod/runtime.hpp"
#if PC_MOD
#include "cr/mod/registry.hpp"
#endif
#include <rainfall/render/texture/texture_pack.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace cr::texpack {
    static bool s_initialized = false;
    static int s_changeListener = 0;
    struct ModPack {
        std::string name;
        std::string path;
        std::string title;
        std::string location;
        bool operator==(const ModPack &) const = default;
    };
    static std::vector<ModPack> s_modPacks;

    namespace {
        constexpr char kListSeparator = '/';

        std::vector<std::string> splitList(const std::string &text) {
            std::vector<std::string> items;
            size_t start = 0;
            while (start < text.size()) {
                const size_t end = std::min(text.find(kListSeparator, start), text.size());
                if (end > start) {
                    items.emplace_back(text.substr(start, end - start));
                }
                start = end + 1;
            }
            return items;
        }

        std::string joinList(const std::vector<std::string> &items) {
            std::string text;
            for (const std::string &item: items) {
                if (!text.empty()) {
                    text += kListSeparator;
                }
                text += item;
            }
            return text;
        }

        std::vector<std::string> currentOrder() {
            std::vector<std::string> order;
            const unsigned int count = rainfall::texpack::getPackCount();
            for (unsigned int index = 0; index < count; ++index) {
                if (const char *name = rainfall::texpack::getPackName(index)) {
                    order.emplace_back(name);
                }
            }
            return order;
        }

        void applyOrder(const std::vector<std::string> &order) {
            std::vector<const char *> names;
            for (const std::string &name: order) {
                names.push_back(name.c_str());
            }
            rainfall::texpack::setPackOrder(names.data(), static_cast<u32>(names.size()));
        }

#if PC_MOD
        constexpr const char *kModTextureDir = "textures";
        constexpr const char *kModPackPrefix = "mod_";

        std::vector<ModPack> collectModPacks() {
            std::vector<ModPack> packs;
            for (const mod::registry::Record &record: mod::registry::snapshot()) {
                if (!record.info.enabled || !record.loaded)
                    continue;
                std::error_code ec;
                const fs::path dir = record.dir / kModTextureDir;
                if (!fs::is_directory(dir, ec))
                    continue;
                const std::string title = record.info.name.empty() ? record.info.id : record.info.name;
                const std::string source = record.source.filename().string();
                packs.push_back({kModPackPrefix + record.info.id, dir.string(), title,
                                 "mods/" + (source.empty() ? record.info.id : source) + "/" + kModTextureDir});
            }
            return packs;
        }
#else
        std::vector<ModPack> collectModPacks() {
            return {};
        }
#endif

        void applyModPacks() {
            std::vector<rainfall::texpack::CustomPackDir> dirs;
            for (const ModPack &pack: s_modPacks)
                dirs.push_back({pack.name.c_str(), pack.path.c_str()});
            rainfall::texpack::setCustomPackDirs(dirs.data(), static_cast<u32>(dirs.size()));
        }

        void syncModPacks() {
            auto packs = collectModPacks();
            if (packs == s_modPacks)
                return;
            const std::vector<ModPack> previous = std::move(s_modPacks);
            s_modPacks = std::move(packs);
            applyModPacks();

            const std::vector<std::string> disabled = splitList(Config::game.disabled_texture_packs.value);
            for (const ModPack &pack: s_modPacks) {
                const bool added = std::find_if(previous.begin(), previous.end(), [&](const ModPack &old) {
                    return old.name == pack.name;
                }) == previous.end();
                if (added && std::find(disabled.begin(), disabled.end(), pack.name) != disabled.end())
                    setPackEnabled(pack.name, true);
            }
        }

        void applySavedState() {
            applyOrder(splitList(Config::game.texture_pack_order.value));
            for (const std::string &name: splitList(Config::game.disabled_texture_packs.value)) {
                rainfall::texpack::setPackEnabled(name.c_str(), false);
            }
        }
    }

    void init() {
        if (s_initialized) {
            return;
        }

        fs::path userDir = Paths::GetUserDir();
        fs::path packDir = userDir / "texturepacks";
        fs::path dumpDir = userDir / "dump";

        Paths::EnsureDirectory(packDir);
        Paths::EnsureDirectory(dumpDir);

        s_modPacks = collectModPacks();
        applyModPacks();

        rainfall::texpack::initCustom(packDir.string().c_str(), dumpDir.string().c_str());
        applySavedState();
        s_initialized = true;
        s_changeListener = mod::subscribeChanged([] { syncModPacks(); });
    }

    void shutdown() {
        if (!s_initialized) {
            return;
        }

        mod::unsubscribeChanged(s_changeListener);
        s_changeListener = 0;
        s_modPacks.clear();

        rainfall::texpack::shutdown();
        s_initialized = false;
    }

    void rescan() {
        if (!s_initialized) {
            return;
        }

        rainfall::texpack::rescan();
    }

    bool isEnabled() {
        return rainfall::texpack::isEnabled() != 0;
    }

    void setEnabled(bool enabled) {
        rainfall::texpack::setEnabled(enabled ? 1 : 0);
    }

    unsigned int getPackCount() {
        return rainfall::texpack::getPackCount();
    }

    unsigned int getTextureCount() {
        return rainfall::texpack::getTextureCount();
    }

    const char *getPackName(unsigned int index) {
        return rainfall::texpack::getPackName(index);
    }

    bool isPackEnabled(unsigned int index) {
        return rainfall::texpack::isPackEnabled(index);
    }

    void setPackEnabled(std::string_view packName, bool enabled) {
        const std::string name(packName);
        rainfall::texpack::setPackEnabled(name.c_str(), enabled);

        std::vector<std::string> disabled = splitList(Config::game.disabled_texture_packs.value);
        std::erase(disabled, name);
        if (!enabled) {
            disabled.push_back(name);
        }
        Config::game.disabled_texture_packs.value = joinList(disabled);
        Config::WriteConfig();
    }

    void movePack(std::string_view packName, unsigned int index) {
        std::vector<std::string> order = currentOrder();
        const auto current = std::find(order.begin(), order.end(), packName);
        if (current == order.end()) {
            return;
        }

        const std::string name = *current;
        order.erase(current);
        order.insert(order.begin() + std::min<size_t>(index, order.size()), name);
        applyOrder(order);
        Config::game.texture_pack_order.value = joinList(order);
        Config::WriteConfig();
    }

    PackLabel describePack(std::string_view packName) {
        for (const ModPack &pack: s_modPacks) {
            if (pack.name == packName)
                return {pack.title, pack.location};
        }
        return {std::string(packName), "texturepacks/" + std::string(packName)};
    }

    const char *getRootDir() {
        return rainfall::texpack::getRootDir();
    }

    fs::path previewPath(std::string_view packName) {
        return fs::path(getRootDir()) / fs::path(std::u8string(packName.begin(), packName.end())) / "preview.png";
    }
} // namespace cr::texpack
