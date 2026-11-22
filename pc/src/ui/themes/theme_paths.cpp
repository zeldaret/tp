#include "cr/ui/themes/paths.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/ui/themes/theme.hpp"

#include <algorithm>
#include <system_error>

namespace cr::ui::themes {
    namespace fs = std::filesystem;

    fs::path builtInDir() {
        return fs::path(Paths::GetLaunchDir()) / "ui";
    }

    fs::path userDir() {
        return Paths::UserDirFolder(::Config::paths.themes_folder.value);
    }

    fs::path unpackDir() {
        return Paths::UserDirFolder(::Config::paths.shader_cache.value) / "themes";
    }

    std::vector<fs::path> sortedEntries(const fs::path &dir) {
        std::vector<fs::path> entries;
        std::error_code ec;
        for (const auto &entry: fs::directory_iterator(dir, ec))
            entries.push_back(entry.path());
        std::sort(entries.begin(), entries.end());
        return entries;
    }

    std::vector<fs::path> archivesIn(const fs::path &dir) {
        std::vector<fs::path> archives;
        for (const fs::path &path: sortedEntries(dir)) {
            std::error_code ec;
            if (fs::is_regular_file(path, ec) && path.extension() == kArchiveExtension)
                archives.push_back(path);
        }
        return archives;
    }

    fs::path pathFromUtf8(std::string_view text) {
        return fs::path(std::u8string(text.begin(), text.end()));
    }

    std::string utf8FromPath(const fs::path &path) {
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
    }
}
