#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/config/qol_presets.hpp"
#include "cr/core/settings/settings.hpp"
#include "cr/ui/overlay.hpp"

#include <algorithm>

namespace cr::ui::bridge {
    namespace {
        constexpr int kCreactFull = 0;
        constexpr int kCreactDisabled = 2;
        constexpr float kOriginalHeight = 480.0f;
        constexpr float kMaxRenderScale = 6.0f;

        void applySetting(const char *id, const settings::Value &value) {
            if (const settings::Entry *entry = settings::find(id))
                settings::set(*entry, value);
        }

        float nativeRenderScale() {
#if PLATFORM_ANDROID || PLATFORM_IOS
            return 1.0f;
#else
            const SurfaceMetrics metrics = overlay().metrics();
            const float height = static_cast<float>(metrics.logicalHeight) * metrics.scale;
            return std::clamp(height / kOriginalHeight, 1.0f, kMaxRenderScale);
#endif
        }

        class PlayStyle final : public Module {
        public:
            PlayStyle() {
                on("playstyle/choose", &PlayStyle::choose);
            }

        private:
            static void choose(const Json &message) {
                const bool vanilla = message.value("style", "cr") == "vanilla";
                const bool menuEnabled = message.value("menuEnabled", true);

                applySetting("enhancements.qol_preset", static_cast<int>(vanilla ? QolPreset::Original : QolPreset::CourageReborn));
                applySetting("display.frame_interpolation", !vanilla);
                applySetting("display.fps_limit", vanilla ? 30 : 0);
                applySetting("game.creact_mode", menuEnabled ? kCreactFull : kCreactDisabled);

                Config::display.render_scale.value = vanilla ? 1.0f : nativeRenderScale();
                Config::game.play_style_chosen.value = true;
                Config::WriteConfig();
            }
        };

        CR_BRIDGE_MODULE(PlayStyle)
    } // namespace
} // namespace cr::ui::bridge
