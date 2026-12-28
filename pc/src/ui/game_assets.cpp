#include "cr/ui/game_assets.hpp"

#include "cr/report/screen.hpp"
#include "cr/ui/game_images.hpp"
#include "cr/ui/qr_codes.hpp"
#include "cr/ui/screenshots.hpp"
#if PC_MOD
#include "cr/modbrowser/images.hpp"
#endif
#include "cr/mod/texture_pack.hpp"
#include "cr/ui/themes/registry.hpp"

#if PC_MOD
#include "cr/mod/registry.hpp"
#endif

#include <fstream>
#include <optional>
#include <string_view>
#include <system_error>
#include <utility>

namespace cr::ui {
    namespace {
        constexpr std::string_view kEngineDir = "shaders";

        bool isEngineAsset(std::string_view relPath) {
            return relPath.starts_with(kEngineDir) && (relPath.size() == kEngineDir.size() || relPath[kEngineDir.size()] == '/');
        }

        constexpr std::string_view kPackPrefix = "texturepacks/";
        constexpr std::string_view kPreviewSuffix = "/preview.png"; // T

        bool isPackPreview(std::string_view relPath) {
            if (!relPath.starts_with(kPackPrefix) || !relPath.ends_with(kPreviewSuffix))
                return false;

            const std::string_view name = relPath.substr(kPackPrefix.size(), relPath.size() - kPackPrefix.size() - kPreviewSuffix.size());
            return !name.empty() && !name.starts_with('.') && name.find_first_of("/\\:") == std::string_view::npos;
        }

        bool isScreenshot(std::string_view relPath) {
            return relPath.starts_with(screenshots::kPrefix);
        }

        std::string_view screenshotPath(std::string_view relPath) {
            relPath.remove_prefix(screenshots::kPrefix.size());
            return relPath;
        }

        std::string_view packName(std::string_view relPath) {
            relPath.remove_prefix(kPackPrefix.size());
            relPath.remove_suffix(kPreviewSuffix.size());
            return relPath;
        }

        constexpr std::string_view kModAssetDir = "assets";

        std::filesystem::path modAssetPath(std::string_view relPath) {
#if PC_MOD
            const size_t slash = relPath.find('/');
            if (slash == std::string_view::npos || slash == 0)
                return {};

            const std::string_view file = relPath.substr(slash + 1);
            if (file.empty() || file.front() == '/' || file.find("..") != std::string_view::npos || file.find('\\') != std::string_view::npos)
                return {};

            const std::optional<mod::registry::Record> record = mod::registry::find(relPath.substr(0, slash));
            if (!record || record->dir.empty())
                return {};
            return record->dir / kModAssetDir / std::filesystem::path(std::u8string(file.begin(), file.end()));
#else
            (void) relPath;
            return {};
#endif
        }

        std::filesystem::path toPath(std::string_view text) {
            return std::filesystem::path(std::u8string(text.begin(), text.end()));
        }

        std::string fromPath(const std::filesystem::path &path) {
            const std::u8string text = path.u8string();
            return std::string(text.begin(), text.end());
        }
    }

    GameAssetSource::GameAssetSource(std::filesystem::path root, std::filesystem::path engineRoot)
        : root_(std::move(root)), engineRoot_(std::move(engineRoot)) {
    }

    bool GameAssetSource::read(const std::string &relPath, std::vector<std::uint8_t> &out) const {
        out.clear();
        if (gameImages::handles(relPath))
            return gameImages::read(relPath, out);
        if (qrCodes::handles(relPath))
            return qrCodes::read(relPath, out);
#if PC_MOD
        if (modbrowser::images::handles(relPath))
            return modbrowser::images::read(relPath, out);
#endif
        if (relPath == report::screen::kImageName) {
            out = report::screen::png();
            return !out.empty();
        }
        if (isScreenshot(relPath))
            return screenshots::read(screenshotPath(relPath), out);

        std::ifstream file(pathOf(relPath), std::ios::binary | std::ios::ate);
        if (!file)
            return false;

        const std::streamoff size = file.tellg();
        if (size <= 0)
            return false;

        out.resize(static_cast<size_t>(size));
        file.seekg(0);
        file.read(reinterpret_cast<char *>(out.data()), size);
        return static_cast<bool>(file);
    }

    bool GameAssetSource::exists(const std::string &relPath) const {
        if (gameImages::handles(relPath)) {
            std::vector<std::uint8_t> png;
            return gameImages::read(relPath, png);
        }
        if (qrCodes::handles(relPath)) {
            std::vector<std::uint8_t> png;
            return qrCodes::read(relPath, png);
        }
#if PC_MOD
        if (modbrowser::images::handles(relPath)) {
            std::vector<std::uint8_t> image;
            return modbrowser::images::read(relPath, image);
        }
#endif
        if (relPath == report::screen::kImageName)
            return !report::screen::png().empty();
        if (isScreenshot(relPath))
            return screenshots::exists(screenshotPath(relPath));

        std::error_code ec;
        return std::filesystem::is_regular_file(pathOf(relPath), ec);
    }

    bool GameAssetSource::list(const std::string &relDir, std::vector<std::string> &out) const {
        std::error_code ec;
        const std::filesystem::path dir = pathOf(relDir);
        if (!std::filesystem::is_directory(dir, ec))
            return false;

        std::string prefix = relDir;
        if (!prefix.empty() && prefix.back() != '/')
            prefix += '/';

        for (const auto &entry: std::filesystem::directory_iterator(dir, ec)) {
            if (entry.is_regular_file(ec))
                out.push_back(prefix + fromPath(entry.path().filename()));
        }
        return true;
    }

    std::filesystem::path GameAssetSource::pathOf(const std::string &relPath) const {
        if (relPath.starts_with(themes::kAssetPrefix))
            return themes::assetPath(relPath);
        if (isEngineAsset(relPath))
            return engineRoot_ / toPath(relPath);
        if (isPackPreview(relPath))
            return texpack::previewPath(packName(relPath));
        if (std::filesystem::path modAsset = modAssetPath(relPath); !modAsset.empty())
            return modAsset;
        return relPath.empty() ? root_ : root_ / toPath(relPath);
    }
}
