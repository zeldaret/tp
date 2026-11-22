#ifndef CR_UI_THEMES_REGISTRY_HPP
#define CR_UI_THEMES_REGISTRY_HPP

#include "cr/ui/themes/theme.hpp"

#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace cr::ui::themes {
    std::vector<Theme> list();

    std::optional<Theme> find(std::string_view id);

    std::filesystem::path assetPath(std::string_view relPath);
}

#endif
