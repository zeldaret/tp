#ifndef CR_UI_THEMES_PATHS_HPP
#define CR_UI_THEMES_PATHS_HPP

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace cr::ui::themes {
    std::filesystem::path builtInDir();

    std::filesystem::path userDir();

    std::filesystem::path unpackDir();

    std::vector<std::filesystem::path> sortedEntries(const std::filesystem::path &dir);

    std::vector<std::filesystem::path> archivesIn(const std::filesystem::path &dir);

    std::filesystem::path pathFromUtf8(std::string_view text);

    std::string utf8FromPath(const std::filesystem::path &path);
}

#endif
