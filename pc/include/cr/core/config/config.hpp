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
    ConfigEntry<int> version = CONFIG_ENTRY("version", META_VERSION);
    ConfigEntry<bool> verbose_logging = CONFIG_ENTRY("verbose_logging", false);

    auto entries() {
        return std::tie(version, verbose_logging);
    }
};

// Toggled off config entry helper
static inline ConfigEntry<bool> CONFIG_ENTRY_BOOLEAN(std::string key) {
    return CONFIG_ENTRY(key, false);
}

/* Enhancements */
// Todo: Subsections? Could be done via. CustomSection
struct EnhancementConfig {
    const char* header = "qol";

    /* PRESET */
    ConfigEntry<int> qol_preset = CONFIG_ENTRY("qol_preset", 0);

    /* GRAPHICS */
    ConfigEntry<int> bloom             = CONFIG_ENTRY("bloom", 100);
    ConfigEntry<bool> enhanced_bloom   = CONFIG_ENTRY("enhanced_bloom", true);
    ConfigEntry<int> dof               = CONFIG_ENTRY("dof", -255);
    ConfigEntry<bool> manual_dof       = CONFIG_ENTRY_BOOLEAN("manual_dof");
    ConfigEntry<int> water_tex         = CONFIG_ENTRY("water_tex", 0);
    ConfigEntry<bool> mirror_mode      = CONFIG_ENTRY_BOOLEAN("mirror_mode");
    ConfigEntry<bool> show_fps_counter = CONFIG_ENTRY_BOOLEAN("show_fps_counter");
    ConfigEntry<float> fps_counter_scale = CONFIG_ENTRY("fps_counter_scale", 1.0f);
    ConfigEntry<bool> draw_map_outline = { "draw_map_outline", true };

    /* MOVEMENT */
    ConfigEntry<float> climb_speed      = CONFIG_ENTRY("climb_speed", 1.0f);
    ConfigEntry<float> iron_boots_speed = CONFIG_ENTRY("iron_boots_speed", 0.1f);
    ConfigEntry<int>  hookshot_vines    = CONFIG_ENTRY("hookshot_vines", 0);
    ConfigEntry<bool> agile_everywhere  = CONFIG_ENTRY_BOOLEAN("agile_everywhere");
    ConfigEntry<bool> gallop_everywhere = CONFIG_ENTRY_BOOLEAN("gallop_everywhere");
    ConfigEntry<bool> hold_roll         = CONFIG_ENTRY_BOOLEAN("hold_roll");
    ConfigEntry<bool> infinite_spinner   = CONFIG_ENTRY_BOOLEAN("infinite_spinner");
    ConfigEntry<float> spinner_speed     = CONFIG_ENTRY("spinner_speed", 1.0f);

    /* COMBAT */
    ConfigEntry<float>  damage_taken_multiplier = CONFIG_ENTRY("damage_taken_multiplier", 1.0f);
    ConfigEntry<float>  damage_dealt_multiplier = CONFIG_ENTRY("damage_dealt_multiplier", 1.0f);

    /* WOLF */
    ConfigEntry<int>  wolf_sense_intensity = CONFIG_ENTRY("wolf_sense_intensity", 100);
    ConfigEntry<float> tears_collect_speed = CONFIG_ENTRY("tears_collect_speed", 1.0f);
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
    ConfigEntry<bool> one_frame_map_transitions = CONFIG_ENTRY_BOOLEAN("one_frame_map_transitions");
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
    ConfigEntry<float> hd_cam_sensitivity_x = CONFIG_ENTRY("hd_cam_sensitivity_x",1.0f);
    ConfigEntry<float> hd_cam_sensitivity_y = CONFIG_ENTRY("hd_cam_sensitivity_y",0.5f);
    ConfigEntry<bool> hd_cam_invert_x = CONFIG_ENTRY("hd_cam_invert_x", false);

    /* GAMEPLAY */
    ConfigEntry<bool> disable_lament_battle_music = CONFIG_ENTRY_BOOLEAN("disable_lament_battle_music");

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
            one_frame_map_transitions,
            rupee_anim,
            instant_text,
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

            /* GAMEPLAY */
            disable_lament_battle_music
        );
    }
};

/* Display */
struct DisplayConfig {
    const char* header = "display";
    ConfigEntry<int>   width              = CONFIG_ENTRY("width", 1280);
    ConfigEntry<int>   height             = CONFIG_ENTRY("height", 720);
    ConfigEntry<int>   fps_limit          = CONFIG_ENTRY("fps_limit", 30);
    ConfigEntry<bool>  fps_counter        = CONFIG_ENTRY_BOOLEAN("fps_counter");
    #if PLATFORM_ANDROID || PLATFORM_IOS
    ConfigEntry<float> render_scale       = CONFIG_ENTRY("render_scale", 1.0f);
    ConfigEntry<int>   window_mode        = CONFIG_ENTRY("window_mode",  (int)WindowMode::FULLSCREEN);
    #else
    ConfigEntry<float> render_scale       = CONFIG_ENTRY("render_scale", 2.25f);
    ConfigEntry<int>   window_mode        = CONFIG_ENTRY("window_mode",  (int)WindowMode::WINDOWED);
    #endif
    ConfigEntry<int>   backend            = CONFIG_ENTRY("backend", (int)BackendChoice::AUTO);
    ConfigEntry<bool>  vsync              = CONFIG_ENTRY_BOOLEAN("vsync");
    ConfigEntry<bool>  blos_patched       = CONFIG_ENTRY_BOOLEAN("blos_patched");
    ConfigEntry<bool>  scale_menus        = CONFIG_ENTRY_BOOLEAN("scale_menus");
    ConfigEntry<int>   aspect_ratio       = CONFIG_ENTRY("aspect_ratio", (int)AspectRatio::DYNAMIC);
    ConfigEntry<bool>  frame_interpolation = CONFIG_ENTRY("frame_interpolation", true);
    ConfigEntry<float> turbo_speed        = CONFIG_ENTRY("turbo_speed", 2.0f);
    ConfigEntry<int>   shadow_quality     = CONFIG_ENTRY("shadow_quality", 1);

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
            frame_interpolation,
            turbo_speed,
            shadow_quality
        );
    }
};

/* Pathing */
struct PathConfig {
    const char* header = "paths";
    ConfigEntry<std::string> data_path       = CONFIG_ENTRY("data_path",   std::string("")); // This is NOT the same as game_data. game_data lives inside of this.
    ConfigEntry<std::string> mods_folder     = CONFIG_ENTRY("mods_folder", std::string(MODS_FOLDERNAME));
    ConfigEntry<std::string> themes_folder   = CONFIG_ENTRY("themes_folder", std::string(THEMES_FOLDERNAME));
    ConfigEntry<std::string> game_folder     = CONFIG_ENTRY("game_folder", std::string(GAME_FOLDERNAME));
    ConfigEntry<std::string> save_folder     = CONFIG_ENTRY("save_folder", std::string(SAVES_FOLDERNAME));
    ConfigEntry<std::string> shader_cache    = CONFIG_ENTRY("cache_folder", std::string(CACHE_FOLDERNAME));
    ConfigEntry<std::string> crash_dumps     = CONFIG_ENTRY("crash_dumps", std::string(CRASH_FOLDERNAME));
    ConfigEntry<std::string> log_dumps       = CONFIG_ENTRY("log_dumps", std::string(LOGS_FOLDERNAME));

    ConfigEntry<std::string> active_save     = CONFIG_ENTRY("active_save",  std::string("gczelda2"));

    auto entries() {
        return std::tie(
            data_path, 
            mods_folder, 
            themes_folder,
            game_folder, 
            save_folder,
            shader_cache,
            active_save
        );
    }
};

/* Game */
struct GameConfig {
    const char* header = "game";
    /** OS language id (0–6), or -1 to match system locale from available ROM packs. */
    ConfigEntry<int> language = CONFIG_ENTRY("language", -1);
    ConfigEntry<bool> play_style_chosen = CONFIG_ENTRY_BOOLEAN("play_style_chosen");
    ConfigEntry<int> creact_mode = CONFIG_ENTRY("creact_mode", 0);
    ConfigEntry<float> creact_ui_scale = CONFIG_ENTRY("creact_ui_scale", 1.0f);
    ConfigEntry<int> ui_form_factor = CONFIG_ENTRY("ui_form_factor", 0);
    ConfigEntry<std::string> texture_pack_order = CONFIG_ENTRY("texture_pack_order", std::string(""));
    ConfigEntry<std::string> disabled_texture_packs = CONFIG_ENTRY("disabled_texture_packs", std::string(""));
    ConfigEntry<std::string> ui_theme = CONFIG_ENTRY("ui_theme", std::string("default"));
    ConfigEntry<bool> menu_music_muted = CONFIG_ENTRY_BOOLEAN("menu_music_muted");
    ConfigEntry<bool> menu_screenshots = CONFIG_ENTRY_BOOLEAN("menu_screenshots");
    ConfigEntry<std::string> hidden_menu_screenshots = CONFIG_ENTRY("hidden_menu_screenshots", std::string(""));

    auto entries() {
        return std::tie(language, play_style_chosen, creact_mode, creact_ui_scale, ui_form_factor, texture_pack_order,
                        disabled_texture_packs, ui_theme, menu_music_muted, menu_screenshots, hidden_menu_screenshots);
    }
};

/* Audio */
struct AudioConfig {
    const char* header = "audio";
    ConfigEntry<int> music_vol      = CONFIG_ENTRY("music_vol", 100);
    ConfigEntry<int> sfx_vol        = CONFIG_ENTRY("sfx_vol", 100);
    ConfigEntry<int> audio_mode     = CONFIG_ENTRY("audio_mode", 1);
    ConfigEntry<bool> reverb_enabled = CONFIG_ENTRY("reverb_enabled", true);

    auto entries() {
        return std::tie(
            music_vol, 
            sfx_vol, 
            audio_mode, 
            reverb_enabled
        );
    }
};

struct UpdaterConfig {
    const char* header = "updater";
    ConfigEntry<bool> auto_check = CONFIG_ENTRY("auto_check", true);

    auto entries() {
        return std::tie(auto_check);
    }
};

/* Freecam */
struct FreecamConfig {
    const char* header = "freecam";
    ConfigEntry<float> speed           = CONFIG_ENTRY("speed", 300.0f);
    ConfigEntry<float> look_speed      = CONFIG_ENTRY("look_speed", 1.0f);
    ConfigEntry<bool>  invert_y        = CONFIG_ENTRY_BOOLEAN("invert_y");
    ConfigEntry<bool>  control_camera  = CONFIG_ENTRY("control_camera", true);
    ConfigEntry<bool>  freeze_world    = CONFIG_ENTRY_BOOLEAN("freeze_world");
    ConfigEntry<bool>  hide_hud        = CONFIG_ENTRY("hide_hud", true);
    ConfigEntry<bool>  hide_panel      = CONFIG_ENTRY_BOOLEAN("hide_panel");
    ConfigEntry<bool>  exit_on_damage  = CONFIG_ENTRY("exit_on_damage", true);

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

    ConfigEntry<std::string> tunic_cap_color = CONFIG_ENTRY("tunic_cap_color", std::string("default"));
    ConfigEntry<std::string> tunic_torso_color = CONFIG_ENTRY("tunic_torso_color", std::string("default"));
    ConfigEntry<std::string> tunic_waist_color = CONFIG_ENTRY("tunic_waist_color", std::string("default"));
    ConfigEntry<std::string> zora_cap_color = CONFIG_ENTRY("zora_cap_color", std::string("default"));
    ConfigEntry<std::string> zora_helmet_color = CONFIG_ENTRY("zora_helmet_color", std::string("default"));
    ConfigEntry<std::string> zora_torso_color = CONFIG_ENTRY("zora_torso_color", std::string("default"));
    ConfigEntry<std::string> zora_scales_color = CONFIG_ENTRY("zora_scales_color", std::string("default"));
    ConfigEntry<std::string> zora_flippers_color = CONFIG_ENTRY("zora_flippers_color", std::string("default"));
    ConfigEntry<std::string> lantern_glow_color = CONFIG_ENTRY("lantern_glow_color", std::string("default"));
    ConfigEntry<std::string> wooden_sword_color = CONFIG_ENTRY("wooden_sword_color", std::string("default"));
    ConfigEntry<std::string> master_sword_blade_color = CONFIG_ENTRY("master_sword_blade_color", std::string("default"));
    ConfigEntry<std::string> master_sword_handle_color = CONFIG_ENTRY("master_sword_handle_color", std::string("default"));
    ConfigEntry<std::string> light_sword_glow_color = CONFIG_ENTRY("light_sword_glow_color", std::string("default"));
    ConfigEntry<std::string> boomerang_color = CONFIG_ENTRY("boomerang_color", std::string("default"));
    ConfigEntry<std::string> iron_boots_color = CONFIG_ENTRY("iron_boots_color", std::string("default"));
    ConfigEntry<std::string> spinner_color = CONFIG_ENTRY("spinner_color", std::string("default"));
    ConfigEntry<std::string> heart_color = CONFIG_ENTRY("heart_color", std::string("default"));
    ConfigEntry<std::string> rupee_color = CONFIG_ENTRY("rupee_color", std::string("default"));
    ConfigEntry<std::string> a_button_color = CONFIG_ENTRY("a_button_color", std::string("default"));
    ConfigEntry<std::string> b_button_color = CONFIG_ENTRY("b_button_color", std::string("default"));
    ConfigEntry<std::string> x_button_color = CONFIG_ENTRY("x_button_color", std::string("default"));
    ConfigEntry<std::string> y_button_color = CONFIG_ENTRY("y_button_color", std::string("default"));
    ConfigEntry<std::string> z_button_color = CONFIG_ENTRY("z_button_color", std::string("default"));
    ConfigEntry<std::string> midna_hair_base_color = CONFIG_ENTRY("midna_hair_base_color", std::string("default"));
    ConfigEntry<std::string> midna_hair_tips_color = CONFIG_ENTRY("midna_hair_tips_color", std::string("default"));
    ConfigEntry<std::string> midna_charge_ring_color = CONFIG_ENTRY("midna_charge_ring_color", std::string("default"));
    ConfigEntry<std::string> links_hair_color = CONFIG_ENTRY("links_hair_color", std::string("default"));
    ConfigEntry<std::string> epona_color = CONFIG_ENTRY("epona_color", std::string("default"));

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

    /* Color Helpers */
    static bool parseColor(const std::string& str, uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a);
};

#endif
