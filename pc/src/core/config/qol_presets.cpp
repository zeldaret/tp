#include "cr/core/config/qol_presets.hpp"
#include "cr/core/config/config.hpp"

namespace cr::config {
    namespace {
        void restoreDefaults() {
            const int selectedPreset = Config::enhancements.qol_preset.value;
            Config::enhancements = EnhancementConfig{};
            Config::enhancements.qol_preset.value = selectedPreset;
        }

        void applyWiiU() {
            auto &enhancements = Config::enhancements;
            enhancements.dpad_transform.value = true;
            enhancements.tears_collect_speed.value = 2.0f;
            enhancements.climb_speed.value = 2.0f;
        }

        void applyCourageReborn() {
            auto &enhancements = Config::enhancements;
            enhancements.hold_roll.value = true;
            enhancements.iron_boots_speed.value = 1.0f;

            enhancements.auto_collect_tears.value = true;
            enhancements.retain_wolf_sense.value = true;

            enhancements.intro_skip.value = true;
            enhancements.disp_setup_skip.value = true;
            enhancements.title_skip.value = true;
            enhancements.goat_herding_skip.value = true;
            enhancements.dpad_transform.value = true;

            enhancements.autosave_on_transition.value = true;
            enhancements.tears_collect_speed.value = 2.0f;
            enhancements.climb_speed.value = 2.0f;
        }
    }

    void applyQolPreset(QolPreset preset) {
        if (preset == QolPreset::Custom) {
            return;
        }
        restoreDefaults();
        switch (preset) {
            case QolPreset::WiiU:
                applyWiiU();
                break;
            case QolPreset::CourageReborn:
                applyCourageReborn();
                break;
            case QolPreset::Original:
            case QolPreset::Custom:
                break;
        }
    }
}
