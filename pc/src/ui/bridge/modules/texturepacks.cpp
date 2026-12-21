#include "cr/ui/bridge/module.hpp"

#include "cr/mod/texture_pack.hpp"

#include <filesystem>
#include <system_error>

namespace cr::ui::bridge {
    namespace {
        Json packList() {
            Json packs = Json::array();
            const unsigned int count = texpack::getPackCount();
            for (unsigned int index = 0; index < count; ++index) {
                const char *name = texpack::getPackName(index);
                if (!name)
                    continue;

                std::error_code error;
                const bool preview = std::filesystem::is_regular_file(texpack::previewPath(name), error);
                const texpack::PackLabel label = texpack::describePack(name);
                packs.push_back({
                    {"id", name},
                    {"name", label.name},
                    {"path", label.path},
                    {"preview", preview},
                    {"enabled", texpack::isPackEnabled(index)}
                });
            }
            return packs;
        }

        Json packState() {
            return {
                {"enabled", texpack::isEnabled()},
                {"textureCount", texpack::getTextureCount()},
            };
        }

        class TexturePacks final : public Module {
        public:
            TexturePacks() {
                answer("texturepacks/list", &TexturePacks::list);
                answer("texturepacks/state", &TexturePacks::state);
                on("texturepacks/enable", &TexturePacks::enable);
                on("texturepacks/rescan", &TexturePacks::rescan);
                on("texturepacks/pack-enable", &TexturePacks::enablePack);
                on("texturepacks/move", &TexturePacks::move);
            }

        private:
            static Json list(const Json &) {
                return packList();
            }

            static Json state(const Json &) {
                return packState();
            }

            void enable(const Json &message) {
                texpack::setEnabled(message.value("enabled", true));
                announce();
            }

            void rescan(const Json &) {
                texpack::rescan();
                announce();
            }

            void enablePack(const Json &message) {
                texpack::setPackEnabled(message.value("id", ""), message.value("enabled", true));
                announce();
            }

            void move(const Json &message) {
                texpack::movePack(message.value("id", ""), message.value("index", 0u));
                announce();
            }

            void announce() const {
                Json event = packState();
                event["type"] = "texturepacks/changed";
                event["packs"] = packList();
                emit(event);
            }
        };

        CR_BRIDGE_MODULE(TexturePacks)
    }
}
