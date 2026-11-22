#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/settings/settings.hpp"
#include "cr/ui/themes/registry.hpp"
#include "cr/ui/themes/runtime.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <optional>
#include <string>

namespace cr::ui::bridge {
    namespace {
        std::string previewUrl(const themes::Theme &theme) {
            if (theme.preview.empty())
                return "";
            return std::string(themes::kAssetPrefix) + theme.id + "/" + theme.preview;
        }

        Json describe(const themes::Theme &theme) {
            return {
                {"id", theme.id},
                {"name", theme.name},
                {"author", theme.author},
                {"version", theme.version},
                {"bridge", theme.bridge},
                {"description", theme.description},
                {"preview", theme.preview},
                {"previewUrl", previewUrl(theme)},
                {"previewWidth", theme.previewWidth},
                {"previewHeight", theme.previewHeight},
                {"active", theme.id == themes::activeId()},
                {"selected", theme.id == ::Config::game.ui_theme.value},
                {"builtIn", theme.builtIn},
                {"packed", theme.packed},
            };
        }

        Json describeAll() {
            Json out = Json::array();
            for (const themes::Theme &theme: themes::list())
                out.push_back(describe(theme));
            return out;
        }

        class Themes final : public Module {
        public:
            Themes() {
                answer("themes/list", &Themes::list);
                on("themes/select", &Themes::select);
                on("themes/rescan", &Themes::rescan);
            }

        private:
            static Json list(const Json &) {
                return describeAll();
            }

            void rescan(const Json &) {
                emit({{"type", "themes/changed"}, {"themes", describeAll()}});
            }

            void select(const Json &message) {
                const std::string id = message.value("id", "");
                const std::optional<themes::Theme> theme = themes::find(id);
                if (!theme) {
                    LOG_WARN("themes/select: unknown theme {}", id);
                    return;
                }

                if (const settings::Entry *entry = settings::find("game.ui_theme"))
                    settings::set(*entry, theme->id);
                settings::save();

                if (theme->id == themes::activeId())
                    emit({{"type", "themes/changed"}, {"themes", describeAll()}});
                else
                    themes::switchTo(*theme);
            }
        };

        CR_BRIDGE_MODULE(Themes)
    } // namespace
} // namespace cr::ui::bridge
