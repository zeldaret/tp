#include "cr/core/settings/catalog.hpp"

#include "cr/audio/volume.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/frames/vdt.hpp"
#include "cr/core/render/render.hpp"
#include "cr/core/service_locator.hpp"
#include "cr/interp/interp.hpp"

#include "d/d_drawlist.h"
#include "m_Do/m_Do_Reset.h"

#include <rainfall/render/rf/renderer.h>

#if RAINFALL_DEV_MODE
#include <rainfall/dev/overlay.h>
#endif

namespace cr::settings {

namespace {

constexpr const char* kRestartNote = "Takes effect after restarting the game";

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

void applyVSync(float) {
    rainfall::renderer::setVSync(Config::display.vsync.value);
}

void applyWindowMode(float) {
    rainfall::renderer::setWindowMode(static_cast<rainfall::WindowMode>(Config::display.window_mode.value));
}

void applyRenderScale(float) {
    const float scale = Config::display.render_scale.value;
    cr::platform::IPlatform* platform = cr::core::service_locator::GetPlatform();
    rainfall::renderer::setRenderScale(platform != nullptr ? platform->ClampRenderScale(scale) : scale);
}

void applySimRate(float) {
    const int limit = Config::display.fps_limit.value;
    const bool interpolate = cr::vdt::exceedsNativeRate(limit);
    const bool deltaTime = interpolate && Config::display.delta_time.value;
    cr::interp::setEnabled(interpolate);
    cr::vdt::requestSimRate(deltaTime ? cr::vdt::simRateForFPS(limit) : 30);
    cr::vdt::setEnabled(deltaTime);
}

void applyShadowQuality(float) {
    dDlst_shadowControl_c::onShadowQualityChanged();
}

void applyAspectRatio(float) {
    cr::render::setAspectRatio(static_cast<AspectRatio>(Config::display.aspect_ratio.value));
}

#if RAINFALL_DEV_MODE || CR_UI_CREACT
void applyFpsCounter(float) {
#if !CR_UI_CREACT
    rainfall::dev::overlaySetFpsCounterVisible(Config::display.fps_counter.value);
#endif
}
#endif

void applyEnhancedBloom(float) {
    rainfall::renderer::setBloomBlur(Config::enhancements.enhanced_bloom.value);
}

void applyMirrorMode(float) {
    rainfall::renderer::setMirrorMode(Config::enhancements.mirror_mode.value);
}

void applyVolume(float) {
    cr::audio::applyConfig();
}

void applyReverb(float) {
    cr::audio::applyReverb();
}

void applyChannels(float) {
    cr::audio::applyChannels();
}

void applyInput(float) {
    Config::input.registerWithRainfall();
}

std::vector<MenuItem> controllerOptions() {
    std::vector<MenuItem> options;
    options.push_back(MenuOption{{
        .label = "Rumble",
        .description = "Let the game vibrate your controller",
        .boolPtr = &Config::input.rumble,
        .onChange = applyInput}});
#ifndef __SWITCH__
    options.push_back(MenuOption{{
        .label = "Background Input",
        .description = "Accept controller input while the window is unfocused",
        .boolPtr = &Config::input.background_input,
        .onChange = applyInput}});
#endif
    std::vector<MenuItem> rebinds = rebindOptions(RebindSource::Gamepad);
    options.insert(options.end(), rebinds.begin(), rebinds.end());
    return options;
}

void backToTitle(float) {
    mDoRst_resetCallBack(0, nullptr);
}

std::vector<MenuItem> nativeOnly(const std::vector<MenuItem>& items) {
    std::vector<MenuItem> out;
    for (const MenuItem& item : items) {
        if (const auto* option = std::get_if<MenuOption>(&item)) {
            if (option->target != MenuTarget::Creact)
                out.push_back(*option);
        } else if (const auto* category = std::get_if<MenuCategory>(&item)) {
            if (category->target == MenuTarget::Creact)
                continue;
            std::vector<MenuItem> contents = nativeOnly(category->contents);
            if (!contents.empty())
                out.push_back(MenuCategory{category->label, category->description, std::move(contents), category->target});
        }
    }
    return out;
}

}  // namespace

const std::vector<MenuItem>& rootItems() {
    static const std::vector<MenuItem> kRootItems = {
        MenuCategory{"Video", "Display and scaling", {
            MenuCategory{"Display", {
#if !(PLATFORM_ANDROID || PLATFORM_IOS || defined(__SWITCH__))
                MenuOption{{
                    .label = "Window Mode",
                    .description = "How the game window is presented",
                    .type = OptionType::Cycle,
                    .choices = {"Windowed", "Borderless", "Fullscreen"},
                    .rawValues = {0, 1, 2},
                    .valuePtr = &Config::display.window_mode.value,
                    .confirmOnChange = true,
                    .onChange = applyWindowMode}},
#endif
                MenuOption{{
                    .label = "Render Resolution",
                    .description = "Internal rendering resolution",
                    .type = OptionType::Cycle,
#if PLATFORM_ANDROID || PLATFORM_IOS
                    .choices = {"Native (448p)", "720p", "1080p", "1440p", "4K (2160p)", "112p", "244p"},
                    .rawValues = {1.0f, scaleForHeight(720), scaleForHeight(1080), scaleForHeight(1440), scaleForHeight(2160), scaleForHeight(112), scaleForHeight(244)},
#else
                    .choices = {"Native (448p)", "720p", "1080p", "1440p", "4K (2160p)"},
                    .rawValues = {1.0f, scaleForHeight(720), scaleForHeight(1080), scaleForHeight(1440), scaleForHeight(2160)},
#endif
                    .fvaluePtr = &Config::display.render_scale.value,
                    .confirmOnChange = true,
                    .preview = true,
                    .onChange = applyRenderScale}},
                MenuOption{{
                    .label = "Aspect Ratio",
                    .description = "Screen aspect ratio",
                    .type = OptionType::Cycle,
                    .choices = {"Dynamic", "4:3", "16:9", "21:9"},
                    .rawValues = {0, 1, 2, 3},
                    .valuePtr = &Config::display.aspect_ratio.value,
                    .preview = true,
                    .onChange = applyAspectRatio}},
                MenuOption{{
                    .label = "FPS Limit",
                    .description = "Maximum frame rate.",
                    .type = OptionType::Cycle,
                    .choices = {"30 FPS", "60 FPS", "90 FPS", "120 FPS", "144 FPS", "165 FPS", "240 FPS", "Unlimited"},
                    .rawValues = {30, 60, 90, 120, 144, 165, 240, 0},
                    .valuePtr = &Config::display.fps_limit.value,
                    .onChange = applySimRate}},
                MenuOption{{
                    .label = "VSync",
                    .description = "Sync frames to the display refresh rate",
                    .boolPtr = &Config::display.vsync.value,
                    .onChange = applyVSync}},
                MenuOption{{
                    .label = "Delta Time",
                    .description = "Update game logic faster than 30 Ticks, increases responsiveness but makes some speedrun tricks not work.",
                    .boolPtr = &Config::display.delta_time.value,
                    .onChange = applySimRate}},
                MenuOption{{
                    .label = "Shadow Quality",
                    .description = "Resolution of real-time shadows",
                    .type = OptionType::Cycle,
                    .choices = {"Low", "Normal", "High", "Ultra"},
                    .rawValues = {0, 1, 2, 3},
                    .valuePtr = &Config::display.shadow_quality.value,
                    .preview = true,
                    .onChange = applyShadowQuality}},
#if !defined(__SWITCH__) && !defined(__ANDROID__)
                MenuOption{{
                    .label = "Graphics Backend",
                    .description = "Which GPU API the renderer runs on",
                    .note = kRestartNote,
                    .type = OptionType::Cycle,
#if HAS_OPENGL_BACKEND
                    .choices = {"Automatic", "Vulkan", "OpenGL"},
                    .rawValues = {0, 1, 2},
#else
                    .choices = {"Automatic", "Vulkan"},
                    .rawValues = {0, 1},
#endif
                    .valuePtr = &Config::display.backend.value}},
#endif
                MenuOption{{
                    .label = "Scale Menus",
                    .description = "Stretch the in-game menus to fill wide screens",
                    .boolPtr = &Config::display.scale_menus.value}},
#if RAINFALL_DEV_MODE || CR_UI_CREACT
                MenuOption{{
                    .label = "FPS Counter",
                    .description = "Show the frame rate in the corner",
                    .boolPtr = &Config::display.fps_counter.value,
                    .onChange = applyFpsCounter}},
#endif
            }},
            MenuCategory{"Effects", {
                MenuOption{{
                    .label = "Bloom",
                    .description = "Bloom intensity",
                    .type = OptionType::Slider,
                    .sliderMin = 0,
                    .sliderMax = 200,
                    .sliderStep = 5,
                    .valuePtr = &Config::enhancements.bloom.value,
                    .unit = OptionUnit::Percent,
                    .preview = true}},
                MenuOption{{
                    .label = "Enhanced Bloom",
                    .description = "Smoother, wider bloom blur",
                    .boolPtr = &Config::enhancements.enhanced_bloom.value,
                    .preview = true,
                    .onChange = applyEnhancedBloom}},
                MenuOption{{
                    .label = "Mirror Mode",
                    .description = "Flip the world horizontally",
                    .boolPtr = &Config::enhancements.mirror_mode.value,
                    .preview = true,
                    .onChange = applyMirrorMode}},
            }},
        }},
        MenuCategory{"Audio", "Volume and output", {
            MenuOption{{
                .label = "Music Volume",
                .description = "Music volume",
                .type = OptionType::Slider,
                .sliderMin = 0,
                .sliderMax = 100,
                .sliderStep = 5,
                .valuePtr = &Config::audio.music_vol.value,
                .unit = OptionUnit::Percent,
                .onChange = applyVolume}},
            MenuOption{{
                .label = "Effects Volume",
                .description = "Sound effects volume",
                .type = OptionType::Slider,
                .sliderMin = 0,
                .sliderMax = 100,
                .sliderStep = 5,
                .valuePtr = &Config::audio.sfx_vol.value,
                .unit = OptionUnit::Percent,
                .onChange = applyVolume}},
            MenuOption{{
                .label = "Channels",
                .description = "Speaker configuration",
                .type = OptionType::Cycle,
                .choices = {"Stereo", "Mono"},
                .rawValues = {0, 1},
                .valuePtr = &Config::audio.channels.value,
                .onChange = applyChannels}},
            MenuOption{{
                .label = "Reverb",
                .description = "Room echo on music and sound effects",
                .boolPtr = &Config::audio.reverb_enabled.value,
                .onChange = applyReverb}},
        }},
        MenuCategory{"Controls", "Camera, sticks and sensitivity", {
            MenuCategory{"Camera", {
                MenuOption{{
                    .label = "HD Camera",
                    .description = "Free right-stick camera like the HD release",
                    .boolPtr = &Config::enhancements.hd_cam_enabled.value}},
                MenuOption{{
                    .label = "Analog Camera",
                    .description = "Orbit freely around Link with the right stick, replaces the HD camera movement",
                    .boolPtr = &Config::enhancements.analog_cam_enabled.value}},
                MenuOption{{
                    .label = "Third-Person Aiming",
                    .description = "Aim items over Link's shoulder",
                    .boolPtr = &Config::enhancements.third_person_aim.value}},
                MenuOption{{
                    .label = "Invert HD Camera X",
                    .description = "Flip the horizontal HD camera direction",
                    .boolPtr = &Config::enhancements.hd_cam_invert_x.value}},
                MenuOption{{
                    .label = "HD Camera Speed X",
                    .description = "Horizontal HD camera speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.hd_cam_sensitivity_x.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "HD Camera Speed Y",
                    .description = "Vertical HD camera speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.hd_cam_sensitivity_y.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "Invert Analog Camera X",
                    .description = "Flip the horizontal analog camera direction",
                    .boolPtr = &Config::enhancements.analog_cam_invert_x.value}},
                MenuOption{{
                    .label = "Analog Camera Speed X",
                    .description = "Horizontal analog camera speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.analog_cam_sensitivity_x.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "Analog Camera Speed Y",
                    .description = "Vertical analog camera speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.25f,
                    .sliderMax = 3.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.analog_cam_sensitivity_y.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "Invert Camera X",
                    .description = "Flip the horizontal camera stick",
                    .boolPtr = &Config::input.invert_x_camera,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Camera Y",
                    .description = "Flip the vertical camera stick",
                    .boolPtr = &Config::input.invert_y_camera,
                    .onChange = applyInput}},
            }},
            MenuCategory{"Sticks", {
                MenuOption{{
                    .label = "Invert Stick X",
                    .description = "Flip the horizontal movement stick",
                    .boolPtr = &Config::input.invert_x,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Stick Y",
                    .description = "Flip the vertical movement stick",
                    .boolPtr = &Config::input.invert_y,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Aiming X",
                    .description = "Flip horizontal aiming",
                    .boolPtr = &Config::input.invert_x_aiming,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Aiming Y",
                    .description = "Flip vertical aiming",
                    .boolPtr = &Config::input.invert_y_aiming,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Left Stick Deadzone",
                    .description = "Ignore small left stick movements",
                    .type = OptionType::Slider,
                    .sliderMin = 0.05f,
                    .sliderMax = 1.0f,
                    .sliderStep = 0.01f,
                    .fvaluePtr = &Config::input.deadzone_left,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Right Stick Deadzone",
                    .description = "Ignore small right stick movements",
                    .type = OptionType::Slider,
                    .sliderMin = 0.05f,
                    .sliderMax = 1.0f,
                    .sliderStep = 0.01f,
                    .fvaluePtr = &Config::input.deadzone_right,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Virtual Notches",
                    .description = "Snap the stick to the GameCube's octagonal gate",
                    .boolPtr = &Config::input.virtual_notches,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Notch Intensity",
                    .description = "How strongly the stick snaps to the gate",
                    .type = OptionType::Slider,
                    .sliderMin = 0.05f,
                    .sliderMax = 1.0f,
                    .sliderStep = 0.05f,
                    .fvaluePtr = &Config::input.virtual_notch_intensity,
                    .onChange = applyInput}},
            }},
            MenuCategory{"Keyboard", rebindOptions(RebindSource::Keyboard)},
            MenuCategory{"Controller", controllerOptions()},
            MenuCategory{"Gyro", {
                MenuOption{{
                    .label = "Gyro Aiming",
                    .description = "Use motion controls for aiming",
                    .boolPtr = &Config::input.gyro_enabled,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Gyro Sensitivity",
                    .description = "Motion aiming speed",
                    .type = OptionType::Slider,
                    .sliderMin = 2.0f,
                    .sliderMax = 30.0f,
                    .sliderStep = 1.0f,
                    .fvaluePtr = &Config::input.gyro_sensitivity,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Gyro X",
                    .description = "Flip horizontal motion aiming",
                    .boolPtr = &Config::input.gyro_invert_x,
                    .onChange = applyInput}},
                MenuOption{{
                    .label = "Invert Gyro Y",
                    .description = "Flip vertical motion aiming",
                    .boolPtr = &Config::input.gyro_invert_y,
                    .onChange = applyInput}},
            }},
        }},
        MenuCategory{"Enhancements", "Quality of life and time savers", {
            MenuCategory{"Preset", {
                MenuOption{{
                    .label = "Preset",
                    .description = "Quality-of-life preset. Changing any option below switches to Custom",
                    .type = OptionType::Cycle,
                    .choices = {"Original", "Wii U", "Courage Reborn", "Custom"},
                    .rawValues = {0, 1, 2, 3},
                    .valuePtr = &Config::enhancements.qol_preset.value}},
            }},
            MenuCategory{"Movement", {
                MenuOption{{
                    .label = "Iron Boots Speed",
                    .description = "Walk speed in the Iron Boots",
                    .type = OptionType::Cycle,
                    .choices = {"Vanilla", "Run", "Bolt"},
                    .rawValues = {0.1f, 1.0f, 1.5f},
                    .fvaluePtr = &Config::enhancements.iron_boots_speed.value}},
                MenuOption{{
                    .label = "Climb Speed",
                    .description = "Multiplier for climbing ladders and vines",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 5.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.climb_speed.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "Agile Everywhere",
                    .description = "Allow agile moves anywhere",
                    .boolPtr = &Config::enhancements.agile_everywhere.value}},
                MenuOption{{
                    .label = "Gallop Everywhere",
                    .description = "Let Epona gallop in every area",
                    .boolPtr = &Config::enhancements.gallop_everywhere.value}},
                MenuOption{{
                    .label = "Frame-Perfect Rolls",
                    .description = "Roll by holding the button",
                    .boolPtr = &Config::enhancements.hold_roll.value}},
                MenuOption{{
                    .label = "Infinite Spinner",
                    .description = "The Spinner never loses speed",
                    .boolPtr = &Config::enhancements.infinite_spinner.value}},
                MenuOption{{
                    .label = "Spinner Speed",
                    .description = "Multiplier for the Spinner's speed",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 5.0f,
                    .sliderStep = 0.25f,
                    .fvaluePtr = &Config::enhancements.spinner_speed.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "D-Pad Wolf Transformation",
                    .description = "Transform with the D-pad",
                    .boolPtr = &Config::enhancements.dpad_transform.value}},
                MenuOption{{
                    .label = "Warp as Human",
                    .description = "Warp without transforming into a wolf",
                    .boolPtr = &Config::enhancements.human_warp.value}},
                MenuOption{{
                    .label = "Retain Wolf Sense on hit",
                    .description = "Keep wolf senses on when getting hit",
                    .boolPtr = &Config::enhancements.retain_wolf_sense.value}},
                MenuOption{{
                    .label = "Auto-Collect Tears",
                    .description = "Tears of Light collect automatically",
                    .boolPtr = &Config::enhancements.auto_collect_tears.value}},
            }},
            MenuCategory{"Combat", {
                MenuOption{{
                    .label = "Damage Dealt",
                    .description = "Multiplier for the damage you deal",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 4.0f,
                    .sliderStep = 0.5f,
                    .fvaluePtr = &Config::enhancements.damage_dealt_multiplier.value,
                    .unit = OptionUnit::Times}},
                MenuOption{{
                    .label = "Damage Taken",
                    .description = "Multiplier for the damage you take",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 4.0f,
                    .sliderStep = 0.5f,
                    .fvaluePtr = &Config::enhancements.damage_taken_multiplier.value,
                    .unit = OptionUnit::Times}},
            }},
            MenuCategory{"Time Savers", {
                MenuOption{{
                    .label = "Skip Boot Logo",
                    .description = "Skip the logos shown on boot",
                    .boolPtr = &Config::enhancements.intro_skip.value}},
                MenuOption{{
                    .label = "Skip Goat Herding",
                    .description = "Skip the goat herding sequences",
                    .boolPtr = &Config::enhancements.goat_herding_skip.value}},
                MenuOption{{
                    .label = "Map Transitions",
                    .description = "Speed up or remove transitions between areas",
                    .type = OptionType::Cycle,
                    .choices = {"Vanilla", "Fast (2x)", "Instant"},
                    .rawValues = {0, 1, 2},
                    .valuePtr = &Config::enhancements.map_transitions.value}},
                MenuOption{{
                    .label = "Instant Text",
                    .description = "Text boxes print instantly",
                    .boolPtr = &Config::enhancements.instant_text.value}},
                MenuOption{{
                    .label = "Fast Saving",
                    .description = "Remove the forced wait when saving, copying, erasing and creating files",
                    .boolPtr = &Config::enhancements.fast_saving.value}},
                MenuOption{{
                    .label = "Skip Rupee Animations",
                    .description = "Skip the pickup animation for new rupees",
                    .boolPtr = &Config::enhancements.rupee_anim.value}},
                MenuOption{{
                    .label = "Turbo Speed",
                    .description = "Game speed while the turbo modifier is held",
                    .type = OptionType::Cycle,
                    .choices = {"2x", "3x", "4x"},
                    .rawValues = {2.0f, 3.0f, 4.0f},
                    .fvaluePtr = &Config::display.turbo_speed.value}},
            }},
            MenuCategory{"Music", {
                MenuOption{{
                    .label = "Disable Lament Battle Music",
                    .description = "Mute battle music during Midna's Desperate Hour",
                    .boolPtr = &Config::enhancements.disable_lament_battle_music.value}},
            }},
        }},
        MenuCategory{"Freecam", "Fly the camera around freely", {
            MenuOption{{
                .label = "Control Camera",
                .description = "Off holds the camera still so you can walk Link around",
                .boolPtr = &Config::freecam.control_camera.value}},
            MenuOption{{
                .label = "Freeze World",
                .description = "Pause the game while the camera keeps moving",
                .boolPtr = &Config::freecam.freeze_world.value}},
            MenuOption{{
                .label = "Move Speed",
                .description = "Camera speed in game units per second",
                .type = OptionType::Slider,
                .sliderMin = 50.0f,
                .sliderMax = 2000.0f,
                .sliderStep = 50.0f,
                .fvaluePtr = &Config::freecam.speed.value}},
            MenuOption{{
                .label = "Look Speed",
                .description = "How fast the mouse and right stick turn the camera",
                .type = OptionType::Slider,
                .sliderMin = 0.25f,
                .sliderMax = 3.0f,
                .sliderStep = 0.25f,
                .fvaluePtr = &Config::freecam.look_speed.value,
                .unit = OptionUnit::Times}},
            MenuOption{{
                .label = "Invert Y",
                .description = "Flip the vertical look direction",
                .boolPtr = &Config::freecam.invert_y.value}},
            MenuOption{{
                .label = "Hide HUD",
                .description = "Hide the HUD while the freecam is on",
                .boolPtr = &Config::freecam.hide_hud.value}},
            MenuOption{{
                .label = "Hide Panel",
                .description = "Hide this panel while flying. Tab brings it back",
                .boolPtr = &Config::freecam.hide_panel.value}},
            MenuOption{{
                .label = "Exit on Damage",
                .description = "Turn the freecam off when Link takes damage",
                .boolPtr = &Config::freecam.exit_on_damage.value}},
        }},
        MenuCategory{"Interface", "Language and menus", {
            MenuCategory{"Language", {
                MenuOption{{
                    .label = "Language",
                    .description = "Game text language",
                    .type = OptionType::Cycle,
                    .choices = {"System", "English", "Deutsch", "Francais", "Espanol", "Italiano"},
                    .rawValues = {-1, 0, 1, 2, 3, 4},
                    .valuePtr = &Config::game.language.value}},
            }},
            MenuCategory{"CR Menu", {
                MenuOption{{
                    .label = "CR Menu Visibility",
                    .description = "Controls the CR menu's boot screen and pause overlay",
                    .note = "Fully Disabled can only be undone from the native in-game options menu",
                    .type = OptionType::Cycle,
                    .choices = {"Full", "Boot Skip", "Fully Disabled"},
                    .rawValues = {0, 1, 2},
                    .valuePtr = &Config::game.creact_mode.value}},
                MenuOption{{
                    .label = "CR Menu Scale",
                    .description = "Size of the CR menu's interface",
                    .type = OptionType::Slider,
                    .sliderMin = 0.5f,
                    .sliderMax = 2.0f,
                    .sliderStep = 0.05f,
                    .fvaluePtr = &Config::game.creact_ui_scale.value,
                    .unit = OptionUnit::Times,
                    .target = MenuTarget::Creact}},
                MenuOption{{
                    .label = "Menu Layout",
                    .description = "Auto picks the handheld layout on phones",
                    .type = OptionType::Cycle,
                    .choices = {"Auto", "Desktop", "Phone"},
                    .rawValues = {0, 1, 2},
                    .valuePtr = &Config::game.ui_form_factor.value,
                    .target = MenuTarget::Creact}},
            }},
            MenuCategory{"Updates", {
                MenuOption{{
                    .label = "Check For Updates",
                    .description = "Look for a new version when the game starts",
                    .boolPtr = &Config::updater.auto_check.value,
                    .target = MenuTarget::Creact}},
            }},
        }},
        MenuOption{{
            .label = "Back To Title",
            .type = OptionType::Action,
            .actionText = "Press A",
            .target = MenuTarget::Native,
            .onChange = backToTitle}},
    };
    return kRootItems;
}

const std::vector<MenuItem>& nativeItems() {
    static const std::vector<MenuItem> kNativeItems = nativeOnly(rootItems());
    return kNativeItems;
}

}  // namespace cr::settings
