#include "cr/core/config/qol_presets.hpp"
#include "cr/core/config/config.hpp"

namespace cr::config {
    namespace {
        void applyOriginal() {
            auto &e = Config::enhancements;
            e.bloom.value = 100;
            e.dof.value = -255;
            e.manual_dof.value = false;
            e.water_tex.value = 0;
            e.mirror_mode.value = false;
            e.draw_map_outline.value = true;

            e.climb_speed.value = 1.0f;
            e.iron_boots_speed.value = 0.1f;
            e.hookshot_vines.value = 0;
            e.agile_everywhere.value = false;
            e.gallop_everywhere.value = false;
            e.hold_roll.value = false;
            e.infinite_spinner.value = false;
            e.spinner_speed.value = 1.0f;

            e.damage_taken_multiplier.value = 1;
            e.damage_dealt_multiplier.value = 1;

            e.wolf_sense_intensity.value = 100;
            e.tears_collect_speed.value = 1.0f;
            e.auto_collect_tears.value = false;
            e.retain_wolf_sense.value = false;

            e.intro_skip.value = false;
            e.disp_setup_skip.value = false;
            e.title_skip.value = false;
            e.story_skip.value = false;
            e.goat_herding_skip.value = false;
            e.one_frame_map_transitions.value = false;
            e.rupee_anim.value = true;
            e.dpad_transform.value = false;
            e.warp_as_human.value = false;
            e.disable_screen_freeze.value = false;

            e.tree_crash.value = false;
            e.items_anywhere.value = false;
            e.infinite_clawshot.value = false;
            e.clawshot_anything.value = false;

            e.autosave_on_transition.value = false;
        }

        void applyWiiU() {
            applyOriginal();
            auto &e = Config::enhancements;
            e.dpad_transform.value = true;
            e.tears_collect_speed.value = 2.0f;
            e.climb_speed.value = 2.0f;
        }

        void applyCourageReborn() {
            applyOriginal();
            auto &e = Config::enhancements;

            e.hold_roll.value = true;
            e.iron_boots_speed.value = 1.0f;

            e.auto_collect_tears.value = true;
            e.retain_wolf_sense.value = true;

            e.intro_skip.value = true;
            e.disp_setup_skip.value = true;
            e.title_skip.value = true;
            e.goat_herding_skip.value = true;
            e.dpad_transform.value = true;

            e.autosave_on_transition.value = true;
            e.tears_collect_speed.value = 2.0f;
            e.climb_speed.value = 2.0f;
        }
    }

    void applyQolPreset(QolPreset preset) {
        switch (preset) {
            case QolPreset::Original:
                applyOriginal();
                break;
            case QolPreset::WiiU:
                applyWiiU();
                break;
            case QolPreset::CourageReborn:
                applyCourageReborn();
                break;
            case QolPreset::Custom:
                break;
        }
    }
}
