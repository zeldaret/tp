#ifndef CR_UI_THEMES_ARCHIVE_HPP
#define CR_UI_THEMES_ARCHIVE_HPP

#include <filesystem>
#include <optional>

namespace cr::ui::themes {
    std::optional<std::filesystem::path> unpack(const std::filesystem::path &archive);

    void pruneUnpacked();
}

#endif
