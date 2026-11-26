#include "cr/ui/themes/registry.hpp"

#include "cr/ui/themes/archive.hpp"
#include "cr/ui/themes/manifest.hpp"
#include "cr/ui/themes/paths.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <system_error>
#include <utility>

namespace cr::ui::themes {
    namespace {
        namespace fs = std::filesystem;

        bool hasId(const std::vector<Theme> &themes, std::string_view id) {
            return std::any_of(themes.begin(), themes.end(), [id](const Theme &theme) { return theme.id == id; });
        }

        void add(std::vector<Theme> &themes, std::optional<Theme> theme, const fs::path &source) {
            if (!theme)
                return;
            if (hasId(themes, theme->id)) {
                LOG_WARN("theme at {} skipped, id {} is already taken", source.string(), theme->id);
                return;
            }
            themes.push_back(std::move(*theme));
        }

        void scanFolders(const fs::path &dir, bool builtIn, std::vector<Theme> &themes) {
            for (const fs::path &path: sortedEntries(dir)) {
                std::error_code ec;
                if (!fs::is_directory(path, ec))
                    continue;
                std::optional<Theme> theme = readManifest(path);
                if (theme)
                    theme->builtIn = builtIn;
                add(themes, std::move(theme), path);
            }
        }

        void scanArchives(const fs::path &dir, std::vector<Theme> &themes) {
            for (const fs::path &path: archivesIn(dir)) {
                const std::optional<fs::path> root = unpack(path);
                if (!root)
                    continue;
                std::optional<Theme> theme = readManifest(*root);
                if (theme)
                    theme->packed = true;
                add(themes, std::move(theme), path);
            }
        }
    }

    std::vector<Theme> list() {
        std::vector<Theme> themes;
        scanFolders(builtInDir(), true, themes);
        scanFolders(userDir(), false, themes);
        scanArchives(userDir(), themes);
        return themes;
    }

    std::optional<Theme> find(std::string_view id) {
        for (Theme &theme: list()) {
            if (theme.id == id)
                return std::move(theme);
        }
        return std::nullopt;
    }

    fs::path assetPath(std::string_view relPath) {
        relPath.remove_prefix(kAssetPrefix.size());
        const size_t slash = relPath.find('/');
        if (slash == std::string_view::npos)
            return {};

        const std::string_view file = relPath.substr(slash + 1);
        const std::optional<Theme> theme = find(relPath.substr(0, slash));
        if (!theme || !isInsideTheme(file))
            return {};
        return theme->root / pathFromUtf8(file);
    }
}
