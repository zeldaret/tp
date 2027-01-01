/*
 * config.h
 * Centralized location for all configuration
 * To add new enhancement:
 * 1. Add an entry to EnhancementConfig
 * 2. Add the entry to the entries() function
 */
#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <rainfall/config/configuration.h>

#include "cr/core/config/input/input_config.hpp"

enum WindowMode {
    WINDOWED            = 0,
    WINDOWED_BORDERLESS = 1,
    FULLSCREEN          = 2
};

enum AspectRatio {
    DYNAMIC = 0,    // whatever the window res is
    STANDARD   = 1, // 4:3
    WIDESCREEN = 2, // 16:9
    ULTRAWIDE  = 3  // 21:9
};

enum BackendChoice {
    AUTO     = 0,
    SDL3_GPU = 1,
    OPENGL   = 2
};

enum CreactMode {
    CREACT_FULL      = 0,
    CREACT_BOOT_SKIP = 1,
    CREACT_DISABLED  = 2
};

enum AssetSourceMode {
    ASSET_SOURCE_DISC_IMAGE          = 0,
    ASSET_SOURCE_EXTRACTED_UNSWAPPED = 1,
    ASSET_SOURCE_EXTRACTED_SWAPPED   = 2
};

enum MapTransitionMode {
    MAP_TRANSITION_VANILLA = 0,
    MAP_TRANSITION_FAST    = 1,
    MAP_TRANSITION_INSTANT = 2
};

/* Default Names */
constexpr static const char* GAME_TITLE = "Courage Reborn";

constexpr static const char* MODS_FOLDERNAME  = "mods";
constexpr static const char* THEMES_FOLDERNAME = "themes";
constexpr static const char* GAME_FOLDERNAME  = "game_data";
constexpr static const char* SAVES_FOLDERNAME = "saves";
constexpr static const char* CACHE_FOLDERNAME = "shader_cache";
constexpr static const char* CRASH_FOLDERNAME = "crash_dumps";
constexpr static const char* LOGS_FOLDERNAME = "logs";
constexpr static const char* SCREENSHOTS_FOLDERNAME = "screenshots";
constexpr static const char* CONFIG_FILENAME  = "config.ini";

/* Configurations */
constexpr static int META_VERSION = 1;
struct MetaConfig {
    const char* header = "meta";
    ConfigEntry<int> version = configEntry("version", META_VERSION);
    ConfigEntry<bool> verbose_logging = configEntry("verbose_logging", false);

    auto entries() {
        return std::tie(version, verbose_logging);
    }
};

// Toggled off config entry helper
static inline ConfigEntry<bool> CONFIG_ENTRY_BOOLEAN(std::string key) {
    return configEntry(key, false);
}

/* Enhancements */
// Todo: Subsections? Could be done via. CustomSection
struct EnhancementConfig {
    const char* header = "qol";

    /* PRESET */
    ConfigEntry<int> qol_preset = configEntry("qol_preset", 0);

    /* GRAPHICS */
    ConfigEntry<int> bloom             = configEntry("bloom", 100);
    ConfigEntry<bool> enhanced_bloom   = configEntry("enhanced_bloom", true);
    ConfigEntry<int> dof               = configEntry("dof", -255);
    ConfigEntry<bool> manual_dof       = CONFIG_ENTRY_BOOLEAN("manual_dof");
    ConfigEntry<int> water_tex         = configEntry("water_tex", 0);
    ConfigEntry<bool> mirror_mode      = CONFIG_ENTRY_BOOLEAN("mirror_mode");
    ConfigEntry<bool> show_fps_counter = CONFIG_ENTRY_BOOLEAN("show_fps_counter");
    ConfigEntry<float> fps_counter_scale = configEntry("fps_counter_scale", 1.0f);
    ConfigEntry<bool> draw_map_outline = { "draw_map_outline", true };

    /* MOVEMENT */
    ConfigEntry<float> climb_speed      = configEntry("climb_speed", 1.0f);
    ConfigEntry<float> iron_boots_speed = configEntry("iron_boots_speed", 0.1f);
    ConfigEntry<int>  hookshot_vines    = configEntry("hookshot_vines", 0);
    ConfigEntry<bool> agile_everywhere  = CONFIG_ENTRY_BOOLEAN("agile_everywhere");
    ConfigEntry<bool> gallop_everywhere = CONFIG_ENTRY_BOOLEAN("gallop_everywhere");
    ConfigEntry<bool> hold_roll         = CONFIG_ENTRY_BOOLEAN("hold_roll");
    ConfigEntry<bool> infinite_spinner   = CONFIG_ENTRY_BOOLEAN("infinite_spinner");
    ConfigEntry<float> spinner_speed     = configEntry("spinner_speed", 1.0f);

    /* COMBAT */
    ConfigEntry<float>  damage_taken_multiplier = configEntry("damage_taken_multiplier", 1.0f);
    ConfigEntry<float>  damage_dealt_multiplier = configEntry("damage_dealt_multiplier", 1.0f);

    /* WOLF */
    ConfigEntry<int>  wolf_sense_intensity = configEntry("wolf_sense_intensity", 100);
    ConfigEntry<float> tears_collect_speed = configEntry("tears_collect_speed", 1.0f);
    ConfigEntry<bool> auto_collect_tears   = CONFIG_ENTRY_BOOLEAN("auto_collect_tears");
    ConfigEntry<bool> retain_wolf_sense    = CONFIG_ENTRY_BOOLEAN("retain_wolf_sense");
    ConfigEntry<bool> human_warp           = CONFIG_ENTRY_BOOLEAN("human_warp");

    /* TIMESAVERS */
    ConfigEntry<bool> intro_skip        = CONFIG_ENTRY_BOOLEAN("intro_skip");
    ConfigEntry<bool> disp_setup_skip   = CONFIG_ENTRY_BOOLEAN("display_skip");
    ConfigEntry<bool> title_skip        = CONFIG_ENTRY_BOOLEAN("title_skip");
    ConfigEntry<bool> story_skip        = CONFIG_ENTRY_BOOLEAN("story_skip");
    ConfigEntry<bool> goat_herding_skip = CONFIG_ENTRY_BOOLEAN("skip_goats");
    ConfigEntry<bool> instant_text  = CONFIG_ENTRY_BOOLEAN("instant_text");
    ConfigEntry<bool> fast_saving   = CONFIG_ENTRY_BOOLEAN("fast_saving");
    ConfigEntry<int> map_transitions = configEntry("map_transitions", (int)MapTransitionMode::MAP_TRANSITION_VANILLA);
    ConfigEntry<bool> rupee_anim        = CONFIG_ENTRY_BOOLEAN("rupee_anim");
    ConfigEntry<bool> dpad_transform    = CONFIG_ENTRY_BOOLEAN("dpad_transform");
    ConfigEntry<bool> warp_as_human     = CONFIG_ENTRY_BOOLEAN("warp_as_human");
    ConfigEntry<bool> disable_screen_freeze = CONFIG_ENTRY_BOOLEAN("disable_screen_freeze");

    /* FUN */
    ConfigEntry<bool> tree_crash        = CONFIG_ENTRY_BOOLEAN("tree_crash");
    ConfigEntry<bool> items_anywhere    = CONFIG_ENTRY_BOOLEAN("items_anywhere");
    ConfigEntry<bool> infinite_clawshot = CONFIG_ENTRY_BOOLEAN("infinite_clawshot");
    ConfigEntry<bool> clawshot_anything = CONFIG_ENTRY_BOOLEAN("clawshot_anything");

    /* SAVING */
    ConfigEntry<bool> autosave_on_transition = CONFIG_ENTRY_BOOLEAN("auto_save");

    /* CONTROLS */
    ConfigEntry<bool> hd_cam_enabled = CONFIG_ENTRY_BOOLEAN("hd_cam_enabled");
    ConfigEntry<bool> third_person_aim = CONFIG_ENTRY_BOOLEAN("third_person_aim");
    ConfigEntry<float> hd_cam_sensitivity_x = configEntry("hd_cam_sensitivity_x",1.0f);
    ConfigEntry<float> hd_cam_sensitivity_y = configEntry("hd_cam_sensitivity_y",0.5f);
    ConfigEntry<bool> hd_cam_invert_x = configEntry("hd_cam_invert_x", false);
    ConfigEntry<bool> analog_cam_enabled = CONFIG_ENTRY_BOOLEAN("analog_cam_enabled");
    ConfigEntry<float> analog_cam_sensitivity_x = configEntry("analog_cam_sensitivity_x",1.0f);
    ConfigEntry<float> analog_cam_sensitivity_y = configEntry("analog_cam_sensitivity_y",1.0f);
    ConfigEntry<bool> analog_cam_invert_x = configEntry("analog_cam_invert_x", false);

    /* GAMEPLAY */
    ConfigEntry<bool> disable_lament_battle_music = CONFIG_ENTRY_BOOLEAN("disable_lament_battle_music");

    bool stickCameraEnabled() const {
        return hd_cam_enabled.value || analog_cam_enabled.value;
    }

    auto entries() {
        return std::tie(
            /* PRESET */
            qol_preset,

            /* GRAPHICS */
            bloom,
            enhanced_bloom,
            dof,
            water_tex,
            mirror_mode,
            show_fps_counter,
            fps_counter_scale,
            draw_map_outline,

            /* MOVEMENT */
            climb_speed,
            iron_boots_speed,
            agile_everywhere,
            hookshot_vines,
            gallop_everywhere,
            hold_roll,
            infinite_spinner,
            spinner_speed,

            /* COMBAT */
            damage_taken_multiplier,
            damage_dealt_multiplier,

            /* WOLF */
            wolf_sense_intensity,
            retain_wolf_sense,
            human_warp,
            auto_collect_tears,
            tears_collect_speed,

            /* TIMESAVERS */
            intro_skip,
            disp_setup_skip,
            title_skip,
            story_skip,
            goat_herding_skip,
            map_transitions,
            rupee_anim,
            instant_text,
            fast_saving,
            warp_as_human,
            dpad_transform,
            disable_screen_freeze,

            /* FUN */
            tree_crash,
            items_anywhere,
            infinite_clawshot,
            clawshot_anything,

            /* SAVING */
            autosave_on_transition,

            /* CONTROLS */
            hd_cam_enabled,
            third_person_aim,
            hd_cam_sensitivity_x,
            hd_cam_sensitivity_y,
            hd_cam_invert_x,
            analog_cam_enabled,
            analog_cam_sensitivity_x,
            analog_cam_sensitivity_y,
            analog_cam_invert_x,

            /* GAMEPLAY */
            disable_lament_battle_music
        );
    }
};

/* Display */
struct DisplayConfig {
    const char* header = "display";
    ConfigEntry<int>   width              = configEntry("width", 1280);
    ConfigEntry<int>   height             = configEntry("height", 720);
    ConfigEntry<int>   fps_limit          = configEntry("fps_limit", 30);
    ConfigEntry<bool>  fps_counter        = CONFIG_ENTRY_BOOLEAN("fps_counter");
    #if PLATFORM_ANDROID || PLATFORM_IOS
    ConfigEntry<float> render_scale       = configEntry("render_scale", 1.0f);
    ConfigEntry<int>   window_mode        = configEntry("window_mode",  (int)WindowMode::FULLSCREEN);
    #else
    ConfigEntry<float> render_scale       = configEntry("render_scale", 2.25f);
    ConfigEntry<int>   window_mode        = configEntry("window_mode",  (int)WindowMode::WINDOWED);
    #endif
    ConfigEntry<int>   backend            = configEntry("backend", (int)BackendChoice::AUTO);
    ConfigEntry<bool>  vsync              = CONFIG_ENTRY_BOOLEAN("vsync");
    ConfigEntry<bool>  blos_patched       = CONFIG_ENTRY_BOOLEAN("blos_patched");
    ConfigEntry<bool>  scale_menus        = CONFIG_ENTRY_BOOLEAN("scale_menus");
    ConfigEntry<int>   aspect_ratio       = configEntry("aspect_ratio", (int)AspectRatio::DYNAMIC);
    ConfigEntry<bool>  delta_time         = configEntry("delta_time", true);
    ConfigEntry<float> turbo_speed        = configEntry("turbo_speed", 2.0f);
    ConfigEntry<int>   shadow_quality     = configEntry("shadow_quality", 1);

    auto entries() {
        return std::tie(
            width, 
            height, 
            fps_limit, 
            fps_counter,
            render_scale, 
            aspect_ratio, 
            window_mode, 
            backend,
            blos_patched,
            vsync,
            scale_menus,
            delta_time,
            turbo_speed,
            shadow_quality
        );
    }
};

/* Pathing */
struct PathConfig {
    const char* header = "paths";
    ConfigEntry<std::string> data_path       = configEntry("data_path",   std::string("")); // This is NOT the same as game_data. game_data lives inside of this.
    ConfigEntry<std::string> mods_folder     = configEntry("mods_folder", std::string(MODS_FOLDERNAME));
    ConfigEntry<std::string> themes_folder   = configEntry("themes_folder", std::string(THEMES_FOLDERNAME));
    ConfigEntry<std::string> game_folder     = configEntry("game_folder", std::string(GAME_FOLDERNAME));
    ConfigEntry<std::string> save_folder     = configEntry("save_folder", std::string(SAVES_FOLDERNAME));
    ConfigEntry<std::string> shader_cache    = configEntry("cache_folder", std::string(CACHE_FOLDERNAME));
    ConfigEntry<std::string> crash_dumps     = configEntry("crash_dumps", std::string(CRASH_FOLDERNAME));
    ConfigEntry<std::string> log_dumps       = configEntry("log_dumps", std::string(LOGS_FOLDERNAME));

    ConfigEntry<std::string> active_save     = configEntry("active_save",  std::string("gczelda2"));
    ConfigEntry<int>         asset_source_mode = configEntry("asset_source_mode", (int)AssetSourceMode::ASSET_SOURCE_EXTRACTED_SWAPPED);
    ConfigEntry<std::string> disc_path         = configEntry("disc_path", std::string(""));

    auto entries() {
        return std::tie(
            data_path, 
            mods_folder, 
            themes_folder,
            game_folder, 
            save_folder,
            shader_cache,
            active_save,
            asset_source_mode,
            disc_path
        );
    }
};

/* Game */
struct GameConfig {
    const char* header = "game";
    /** OS language id (0–6), or -1 to match system locale from available ROM packs. */
    ConfigEntry<int> language = configEntry("language", -1);
    ConfigEntry<bool> play_style_chosen = CONFIG_ENTRY_BOOLEAN("play_style_chosen");
    ConfigEntry<int> creact_mode = configEntry("creact_mode", 0);
    ConfigEntry<float> creact_ui_scale = configEntry("creact_ui_scale", 1.0f);
    ConfigEntry<int> ui_form_factor = configEntry("ui_form_factor", 0);
    ConfigEntry<std::string> texture_pack_order = configEntry("texture_pack_order", std::string(""));
    ConfigEntry<std::string> disabled_texture_packs = configEntry("disabled_texture_packs", std::string(""));
    ConfigEntry<std::string> ui_theme = configEntry("ui_theme", std::string("default"));
    ConfigEntry<bool> menu_music_muted = CONFIG_ENTRY_BOOLEAN("menu_music_muted");
    ConfigEntry<bool> menu_screenshots = CONFIG_ENTRY_BOOLEAN("menu_screenshots");
    ConfigEntry<std::string> hidden_menu_screenshots = configEntry("hidden_menu_screenshots", std::string(""));

    auto entries() {
        return std::tie(language, play_style_chosen, creact_mode, creact_ui_scale, ui_form_factor, texture_pack_order,
                        disabled_texture_packs, ui_theme, menu_music_muted, menu_screenshots, hidden_menu_screenshots);
    }
};

/* Audio */
struct AudioConfig {
    const char* header = "audio";
    ConfigEntry<int> music_vol      = configEntry("music_vol", 100);
    ConfigEntry<int> sfx_vol        = configEntry("sfx_vol", 100);
    ConfigEntry<int> channels       = configEntry("channels", 0);
    ConfigEntry<bool> reverb_enabled = configEntry("reverb_enabled", true);

    auto entries() {
        return std::tie(
            music_vol, 
            sfx_vol, 
            channels, 
            reverb_enabled
        );
    }
};

struct UpdaterConfig {
    const char* header = "updater";
    ConfigEntry<bool> auto_check = configEntry("auto_check", true);

    auto entries() {
        return std::tie(auto_check);
    }
};

/* Freecam */
struct FreecamConfig {
    const char* header = "freecam";
    ConfigEntry<float> speed           = configEntry("speed", 300.0f);
    ConfigEntry<float> look_speed      = configEntry("look_speed", 1.0f);
    ConfigEntry<bool>  invert_y        = CONFIG_ENTRY_BOOLEAN("invert_y");
    ConfigEntry<bool>  control_camera  = configEntry("control_camera", true);
    ConfigEntry<bool>  freeze_world    = CONFIG_ENTRY_BOOLEAN("freeze_world");
    ConfigEntry<bool>  hide_hud        = configEntry("hide_hud", true);
    ConfigEntry<bool>  hide_panel      = CONFIG_ENTRY_BOOLEAN("hide_panel");
    ConfigEntry<bool>  exit_on_damage  = configEntry("exit_on_damage", true);

    auto entries() {
        return std::tie(
            speed,
            look_speed,
            invert_y,
            control_camera,
            freeze_world,
            hide_hud,
            hide_panel,
            exit_on_damage
        );
    }
};

/* Cosmetics */
struct CosmeticsConfig {
    const char* header = "cosmetics";

    ConfigEntry<std::string> tunic_cap_color = configEntry("tunic_cap_color", std::string("default"));
    ConfigEntry<std::string> tunic_torso_color = configEntry("tunic_torso_color", std::string("default"));
    ConfigEntry<std::string> tunic_waist_color = configEntry("tunic_waist_color", std::string("default"));
    ConfigEntry<std::string> zora_cap_color = configEntry("zora_cap_color", std::string("default"));
    ConfigEntry<std::string> zora_helmet_color = configEntry("zora_helmet_color", std::string("default"));
    ConfigEntry<std::string> zora_torso_color = configEntry("zora_torso_color", std::string("default"));
    ConfigEntry<std::string> zora_scales_color = configEntry("zora_scales_color", std::string("default"));
    ConfigEntry<std::string> zora_flippers_color = configEntry("zora_flippers_color", std::string("default"));
    ConfigEntry<std::string> lantern_glow_color = configEntry("lantern_glow_color", std::string("default"));
    ConfigEntry<std::string> wooden_sword_color = configEntry("wooden_sword_color", std::string("default"));
    ConfigEntry<std::string> master_sword_blade_color = configEntry("master_sword_blade_color", std::string("default"));
    ConfigEntry<std::string> master_sword_handle_color = configEntry("master_sword_handle_color", std::string("default"));
    ConfigEntry<std::string> light_sword_glow_color = configEntry("light_sword_glow_color", std::string("default"));
    ConfigEntry<std::string> boomerang_color = configEntry("boomerang_color", std::string("default"));
    ConfigEntry<std::string> iron_boots_color = configEntry("iron_boots_color", std::string("default"));
    ConfigEntry<std::string> spinner_color = configEntry("spinner_color", std::string("default"));
    ConfigEntry<std::string> heart_color = configEntry("heart_color", std::string("default"));
    ConfigEntry<std::string> rupee_color = configEntry("rupee_color", std::string("default"));
    ConfigEntry<std::string> a_button_color = configEntry("a_button_color", std::string("default"));
    ConfigEntry<std::string> b_button_color = configEntry("b_button_color", std::string("default"));
    ConfigEntry<std::string> x_button_color = configEntry("x_button_color", std::string("default"));
    ConfigEntry<std::string> y_button_color = configEntry("y_button_color", std::string("default"));
    ConfigEntry<std::string> z_button_color = configEntry("z_button_color", std::string("default"));
    ConfigEntry<std::string> midna_hair_base_color = configEntry("midna_hair_base_color", std::string("default"));
    ConfigEntry<std::string> midna_hair_tips_color = configEntry("midna_hair_tips_color", std::string("default"));
    ConfigEntry<std::string> midna_charge_ring_color = configEntry("midna_charge_ring_color", std::string("default"));
    ConfigEntry<std::string> links_hair_color = configEntry("links_hair_color", std::string("default"));
    ConfigEntry<std::string> epona_color = configEntry("epona_color", std::string("default"));

    auto entries() {
        return std::tie(
            tunic_cap_color,
            tunic_torso_color,
            tunic_waist_color,
            zora_cap_color,
            zora_helmet_color,
            zora_torso_color,
            zora_scales_color,
            zora_flippers_color,
            lantern_glow_color,
            wooden_sword_color,
            master_sword_blade_color,
            master_sword_handle_color,
            light_sword_glow_color,
            boomerang_color,
            iron_boots_color,
            spinner_color,
            heart_color,
            rupee_color,
            a_button_color,
            b_button_color,
            x_button_color,
            y_button_color,
            z_button_color,
            midna_hair_base_color,
            midna_hair_tips_color,
            midna_charge_ring_color,
            links_hair_color,
            epona_color
        );
    }
};

/* Input delegated to pc_input_config.h */

class Config {
public:
    /* Config Entries */
    static MetaConfig meta;
    static PathConfig paths;
    static DisplayConfig display;
    static EnhancementConfig enhancements;
    static InputConfig input;
    static GameConfig game;
    static AudioConfig audio;
    static CosmeticsConfig cosmetics;
    static UpdaterConfig updater;
    static FreecamConfig freecam;
    
    /* Enum <-> String Helpers */
    static WindowMode strWindowMode(const char* windowMode);    // Throws runtime_error if not valid windowMode
    static const char* fmtWindowMode(WindowMode mode);   // WINDOWED="windowed" : WINDOWED_BORDERLESS="borderless" : FULLSCREEN="fullscreen"
    
    /* INI Helpers */
    static bool ConfigExists();
    static const void ParseConfig();
    static const void WriteConfig();
    static void setReadOnly();

    /* Color Helpers */
    static bool parseColor(const std::string& str, uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a);
};

#endif
