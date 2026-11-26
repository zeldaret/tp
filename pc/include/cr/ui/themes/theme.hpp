#ifndef CR_UI_THEMES_THEME_HPP
#define CR_UI_THEMES_THEME_HPP

#include "cr/core/version.hpp"

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace cr::ui::themes {
    inline constexpr std::string_view kDefaultId = "default";
    inline constexpr std::string_view kAssetPrefix = "game/themes/";
    inline constexpr std::string_view kManifest = "theme.json";
    inline constexpr std::string_view kBundle = "app.bundle.js";
    inline constexpr std::string_view kArchiveExtension = ".crt";
    inline constexpr version::Version kBridgeVersion{1, 0, 0};

    struct AudioFile {
        std::string file;
        float gain = 1.0f;
        bool loop = false;
    };

    using AudioTable = std::map<std::string, AudioFile, std::less<>>;

    struct Theme {
        std::string id;
        std::string name;
        std::string author;
        std::string version;
        std::string description;
        std::string preview;
        int previewWidth = 0;
        int previewHeight = 0;
        std::string bridge;
        AudioTable tracks;
        AudioTable sounds;
        std::filesystem::path root;
        bool builtIn = false;
        bool packed = false;
    };
}

#endif
