#include "cr/core/render/render.hpp"
#include "cr/menu/menu_model.hpp"

#include "cr/audio/volume.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/service_locator.hpp"
#include "cr/interp/interp.hpp"
#include "m_Do/m_Do_Reset.h"
#include "d/d_drawlist.h"

#include <rainfall/render/rf/renderer.h>

#if RAINFALL_DEV_MODE
#include "rainfall/dev/overlay.h"
#endif

namespace cr::menu {

namespace {

std::vector<MenuItem> rebindOptions(RebindSource source) {
    const int slot = source == RebindSource::Keyboard ? 0 : 1;

    std::vector<MenuItem> options;
    for (int action = 0; action < GC_ACTION_COUNT; action++) {
        options.push_back(MenuOption{{
            .label = InputConfig::getActionName(action),
            .type = OptionType::Rebind,
            .rebindSource = source,
            .rebindAction = action,
            .rebindSlot = slot,
        }});
    }
    return options;
}

constexpr float kNativeHeight = 448.0f;

float scaleForHeight(int height) {
    return static_cast<float>(height) / kNativeHeight;
}

void applyRenderScale(float) {
    const float scale = Config::display.render_scale.value;
    cr::platform::IPlatform* pPlatform = cr::core::service_locator::GetPlatform();
    rfRendererSetRenderScale(pPlatform != nullptr ? pPlatform->ClampRenderScale(scale) : scale);
}

}  // namespace

const std::vector<MenuItem>& rootItems() {
    static const std::vector<MenuItem> kRootItems = {
        MenuCategory{"Display", {
            MenuOption{{
                        .label = "VSync Enabled",
                        .boolPtr = &Config::display.vsync.value,
                        .onChange = [](float) { rfRendererSetVSync(Config::display.vsync.value); }}},
            MenuOption{{
                        .label = "Frame Interpolation",
                        .type = OptionType::Toggle,
                        .boolPtr = &Config::display.frame_interpolation.value,
                        .onChange = [](float) {
                            cr::interp::setEnabled(Config::display.frame_interpolation.value);
                            Config::WriteConfig();
                        }}},
            MenuOption{{
                        .label = "FPS Limit",
                        .type = OptionType::Cycle,
                        .choices = {"30", "60", "90", "120", "144", "165", "240", "Unlimited"},
                        .rawValues = {30, 60, 90, 120, 144, 165, 240, 0},
                        .valuePtr = &Config::display.fps_limit.value,
                        .onChange = [](float) { Config::WriteConfig(); }}},
#if RAINFALL_DEV_MODE
            MenuOption{{
                        .label = "FPS Counter",
                        .boolPtr = &Config::display.fps_counter.value,
                        .onChange = [](float) { rfDevOverlaySetFpsCounterVisible(Config::display.fps_counter.value); }}},
#endif
            #if !(PLATFORM_ANDROID || PLATFORM_IOS)
            MenuOption{{
                        .label = "Window Mode",
                        .type = OptionType::Cycle,
                        .choices = {"Windowed", "Borderless", "Fullscreen"},
                        .rawValues = {0, 1, 2},
                        .valuePtr = &Config::display.window_mode.value,
                        .confirmOnChange = true,
                        .onChange = [](float) { rfRendererSetWindowMode(Config::display.window_mode.value); }}},
            #endif
            MenuOption{{
                        .label = "Render Resolution",
                        .type = OptionType::Cycle,
                        #if PLATFORM_ANDROID || PLATFORM_IOS
                        .choices = {"Native (448p)", "720p", "1080p", "1440p", "4K (2160p)", "112p", "244p"},
                        .rawValues = {1.0f, scaleForHeight(720), scaleForHeight(1080), scaleForHeight(1440), scaleForHeight(2160), scaleForHeight(112), scaleForHeight(244)},
                        #else
                        .choices = {"Native (448p)", "720p", "1080p", "1440p", "4K (2160p)"},
                        .rawValues = {1.0f, scaleForHeight(720), scaleForHeight(1080), scaleForHeight(1440), scaleForHeight(2160)},
                        #endif
                        .fvaluePtr = &Config::display.render_scale.value,
                        .onChange = applyRenderScale}},
            MenuOption{{.label = "Shadow Quality",
                        .type = OptionType::Cycle,
                        .choices = {"Low", "Normal", "High", "Ultra"},
                        .rawValues = {0, 1, 2, 3},
                        .valuePtr = &Config::display.shadow_quality.value,
                        .onChange = [](float) {
                            dDlst_shadowControl_c::onShadowQualityChanged();
                            Config::WriteConfig();
                        }}},
            MenuOption{{.label = "Aspect Ratio",
                        .type = OptionType::Cycle,
                        .choices = {"Dynamic", "4:3", "16:9", "21:9"},
                        .rawValues = {0, 1, 2, 3},
                        .valuePtr = &Config::display.aspect_ratio.value,
                        .confirmOnChange = false,
                        .onChange = [](float) { cr::render::setAspectRatio((AspectRatio)Config::display.aspect_ratio.value); }}},
            MenuOption{{.label = "Scale Menus",
                        .type = OptionType::Toggle,
                        .boolPtr = &Config::display.scale_menus.value,
                        .onChange = [](float) {}}},
        }},
        MenuCategory{"Audio", {
            MenuOption{{
                        .label = "Music Volume",
                        .type = OptionType::Slider,
                        .sliderMin = 0,
                        .sliderMax = 100,
                        .sliderStep = 5,
                        .valuePtr = &Config::audio.music_vol.value,
                        .isPercentage = true,
                        .onChange = [](float) { cr::audio::applyConfig(); }}},
            MenuOption{{
                        .label = "SFX Volume",
                        .type = OptionType::Slider,
                        .sliderMin = 0,
                        .sliderMax = 100,
                        .sliderStep = 5,
                        .valuePtr = &Config::audio.sfx_vol.value,
                        .isPercentage = true,
                        .onChange = [](float) { cr::audio::applyConfig(); }}},
        }},

        MenuCategory{"Input", {
            MenuCategory{"Keyboard", rebindOptions(RebindSource::Keyboard)},

            MenuCategory{"Sticks", {
                MenuOption{{
                            .label = "Left Stick Deadzone",
                            .type = OptionType::Slider,
                            .sliderMin = 0.05f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.01f,
                            .fvaluePtr = &Config::input.deadzone_left,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                            }}},
                MenuOption{{
                            .label = "Right Stick Deadzone",
                            .type = OptionType::Slider,
                            .sliderMin = 0.05f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.01f,
                            .fvaluePtr = &Config::input.deadzone_right,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                            }}},
                MenuOption{{.label = "Virtual Notches",
                            .boolPtr = &Config::input.virtual_notches,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                                Config::WriteConfig();
                            }}},
                MenuOption{{
                            .label = "Notch Intensity",
                            .type = OptionType::Slider,
                            .sliderMin = 0.05f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.05f,
                            .fvaluePtr = &Config::input.virtual_notch_intensity,
                            .isPercentage = true,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                            }}},
            }},

            MenuCategory{"Controller", rebindOptions(RebindSource::Gamepad)},

            MenuCategory{"Gyro", {
                MenuOption{{.label = "Gyro Aiming",
                            .boolPtr = &Config::input.gyro_enabled,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                                Config::WriteConfig();
                            }}},
                MenuOption{{
                            .label = "Gyro Sensitivity",
                            .type = OptionType::Slider,
                            .sliderMin = 2.0f,
                            .sliderMax = 30.0f,
                            .sliderStep = 1.0f,
                            .fvaluePtr = &Config::input.gyro_sensitivity,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                            }}},
                MenuOption{{.label = "Invert Gyro Horizontal",
                            .boolPtr = &Config::input.gyro_invert_x,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                                Config::WriteConfig();
                            }}},
                MenuOption{{.label = "Invert Gyro Vertical",
                            .boolPtr = &Config::input.gyro_invert_y,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                                Config::WriteConfig();
                            }}},
            }},

            MenuCategory{"Mouse", {
                MenuOption{{
                            .label = "Mouse Input Enabled",
                            .boolPtr = &Config::input.mouse_mode,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                                Config::WriteConfig();
                            }}},
                MenuOption{{
                            .label = "Mouse Sensitivity",
                            .type = OptionType::Slider,
                            .sliderMin = 0.1f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.05f,
                            .fvaluePtr = &Config::input.mouse_sensitivity,
                            .onChange = [](float) {
                                Config::input.registerWithRainfall();
                            }}},
            }},
            MenuOption{{
                    .label = "Background Input",
                    .boolPtr = &Config::input.background_input,
                    .onChange = [](float) {
                        Config::input.registerWithRainfall();
                        Config::WriteConfig();
                    }
                }}
        }},
        MenuCategory{"Camera", {
            MenuOption{{
                    .label = "HD Cam",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.hd_cam_enabled.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Third-Person Aiming",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.third_person_aim.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Invert Horizontal",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.hd_cam_invert_x.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Horizontal Sensitivity",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.hd_cam_sensitivity_x.value,
                }},
            MenuOption{{
                    .label = "Vertical Sensitivity",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.hd_cam_sensitivity_y.value,
                }},
        }},
        MenuCategory{"Enhancements", {
            MenuCategory{"Graphics", {
                MenuOption{{
                        .label = "Enhanced Bloom",
                        .type = OptionType::Toggle,
                        .boolPtr = &Config::enhancements.enhanced_bloom.value,
                        .onChange = [](float) {
                            rfRendererSetBloomBlur(Config::enhancements.enhanced_bloom.value);
                            Config::WriteConfig();
                        }
                    }},
                MenuOption{{
                        .label = "Mirror Mode",
                        .type = OptionType::Toggle,
                        .boolPtr = &Config::enhancements.mirror_mode.value,
                        .onChange = [](float) {
                            rfRendererSetMirrorMode(Config::enhancements.mirror_mode.value);
                            Config::WriteConfig();
                        }
                    }},
            }},
            MenuCategory{"Time Savers",{
                MenuOption{{
                        .label = "Skip Boot Logo",
                        .boolPtr = &Config::enhancements.intro_skip.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        }
                    }},
                MenuOption{{
                        .label = "Turbo Speed",
                        .type = OptionType::Cycle,
                        .choices = {"2x", "3x", "4x"},
                        .rawValues = {2.0f, 3.0f, 4.0f},
                        .fvaluePtr = &Config::display.turbo_speed.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        }
                    }},
                MenuOption{{
                        .label = "Skip Rupee Animations",
                        .boolPtr = &Config::enhancements.rupee_anim.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        }
                    }},
                MenuOption{{
                        .label = "Iron Boots Speed",
                        .type = OptionType::Cycle,
                        .choices = {"Vanilla", "Run", "Bolt"},
                        .rawValues = {0.1, 1, 1.5},
                        .fvaluePtr = &Config::enhancements.iron_boots_speed.value,
                        .isMultiplier = true,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        },
                    }},
                MenuOption{{
                        .label   = "D-Pad Wolf Transformation",
                        .type    = OptionType::Toggle,
                        .boolPtr = &Config::enhancements.dpad_transform.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        },
                    }},
                MenuOption{{
                        .label   = "Skip Goat Herding",
                        .type    = OptionType::Toggle,
                        .boolPtr = &Config::enhancements.goat_herding_skip.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        },
                    }},
                MenuOption{{
                        .label   = "Instant Map Transitions",
                        .type    = OptionType::Toggle,
                        .boolPtr = &Config::enhancements.one_frame_map_transitions.value,
                        .onChange = [](float) {
                            Config::WriteConfig();
                        },
                    }},
                MenuOption{{
                    .label   = "Auto-Collect Tears",
                    .type    = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.auto_collect_tears.value,
                    }},
            }},
        MenuCategory{ "Accessibility", std::vector<MenuItem>{
            MenuOption{{
                    .label   = "Warp As Human",
                    .type    = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.human_warp.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }}},
            MenuOption{{
                    .label   = "Retain Wolf Sense",
                    .type    = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.retain_wolf_sense.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    },
                }},
            MenuOption{{
                    .label = "Frame-Perfect Rolls",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.hold_roll.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Instant Text Boxes",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.instant_text.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }}
            }},
        MenuCategory{ "Gameplay", std::vector<MenuItem>{
            MenuOption{{
                    .label = "Climb Speed Modifier",
                    .type  = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 5.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.climb_speed.value,
                }},
            MenuOption{{
                    .label = "Infinite Spinner",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.infinite_spinner.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Spinner Speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 5.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.spinner_speed.value,
                }},
            MenuOption{{
                    .label = "Agile Everywhere",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.agile_everywhere.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label = "Gallop Everywhere",
                    .type = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.gallop_everywhere.value,
                    .onChange = [](float) {
                        Config::WriteConfig();
                    }
                }},
            MenuOption{{
                    .label   = "Disable Lament Battle Music",
                    .type    = OptionType::Toggle,
                    .boolPtr = &Config::enhancements.disable_lament_battle_music.value,
                }},
            MenuOption{{
                    .label = "Damage Taken Multiplier",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 4.0f,
                    .sliderStep = 0.5f,
                    .fvaluePtr = &Config::enhancements.damage_taken_multiplier.value
                }},
            MenuOption{{
                    .label = "Damage Dealt Multiplier",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 4.0f,
                    .sliderStep = 0.5f,
                    .fvaluePtr = &Config::enhancements.damage_dealt_multiplier.value
                }}
            }},
        }},
        MenuOption{{
            .label = "Back To Title",
            .type  = OptionType::Action,
            .actionText = "Press A",
            .onChange = [](float _) { mDoRst_resetCallBack(0, nullptr); },
        }}
    };
    return kRootItems;
}

}  // namespace cr::menu
