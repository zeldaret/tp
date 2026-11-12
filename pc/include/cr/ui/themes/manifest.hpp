#ifndef CR_UI_THEMES_MANIFEST_HPP
#define CR_UI_THEMES_MANIFEST_HPP

#include "cr/ui/themes/theme.hpp"

#include <filesystem>
#include <optional>
#include <string_view>

namespace cr::ui::themes {
    bool isInsideTheme(std::string_view relPath);

    std::optional<Theme> readManifest(const std::filesystem::path &root);
}

#endif
