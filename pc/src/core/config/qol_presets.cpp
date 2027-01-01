#include "cr/core/config/qol_presets.hpp"
#include "cr/core/config/config.hpp"

#include <tuple>

namespace cr::config {
    namespace {
        auto personalPreferences(EnhancementConfig &enhancements) {
            return std::tie(
                enhancements.hd_cam_enabled,
                enhancements.third_person_aim,
                enhancements.hd_cam_sensitivity_x,
                enhancements.hd_cam_sensitivity_y,
                enhancements.hd_cam_invert_x,
                enhancements.analog_cam_enabled,
                enhancements.analog_cam_sensitivity_x,
                enhancements.analog_cam_sensitivity_y,
                enhancements.analog_cam_invert_x,
                enhancements.mirror_mode
            );
        }

        void restoreDefaults() {
            EnhancementConfig restored;
            restored.qol_preset = Config::enhancements.qol_preset;
            personalPreferences(restored) = personalPreferences(Config::enhancements);
            Config::enhancements = restored;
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
            enhancements.dpad_transform.value = true;

            enhancements.autosave_on_transition.value = true;
            enhancements.tears_collect_speed.value = 2.0f;
            enhancements.climb_speed.value = 2.0f;
            enhancements.disable_lament_battle_music.value = true;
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

    bool belongsToQolPreset(const void *target) {
        return std::apply([target](const auto &... preference) {
            return ((target != &preference.value) && ...);
        }, personalPreferences(Config::enhancements));
    }
}
