#include "cr/ui/themes/manifest.hpp"

#include "cr/ui/themes/paths.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <system_error>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace cr::ui::themes {
    namespace {
        namespace fs = std::filesystem;

        using Json = nlohmann::json;

        bool isIdChar(char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        }

        bool isValidId(std::string_view id) {
            if (id.empty() || id.front() == '.')
                return false;
            return std::all_of(id.begin(), id.end(), isIdChar);
        }

        std::string jsonString(const Json &object, const char *key) {
            const auto field = object.find(key);
            return field != object.end() && field->is_string() ? field->get<std::string>() : std::string();
        }

        float jsonFloat(const Json &object, const char *key, float fallback) {
            const auto field = object.find(key);
            return field != object.end() && field->is_number() ? field->get<float>() : fallback;
        }

        bool jsonBool(const Json &object, const char *key, bool fallback) {
            const auto field = object.find(key);
            return field != object.end() && field->is_boolean() ? field->get<bool>() : fallback;
        }

        const Json *jsonObject(const Json &object, const char *key) {
            const auto field = object.find(key);
            return field != object.end() && field->is_object() ? &*field : nullptr;
        }

        Json readJson(const fs::path &path) {
            std::ifstream file(path);
            return Json::parse(file, nullptr, false);
        }

        std::string readBridge(const Json &manifest) {
            const Json *engines = jsonObject(manifest, "engines");
            return engines ? jsonString(*engines, "bridge") : std::string();
        }

        bool supportsBridge(const Theme &theme) {
            const version::Version required = version::parse(theme.bridge);
            if (!version::isValid(required)) {
                LOG_WARN("theme {} has no valid engines.bridge version (got \"{}\")", theme.id, theme.bridge);
                return false;
            }
            if (required > kBridgeVersion) {
                LOG_WARN("theme {} needs bridge {} or newer, this build provides {}.{}.{}", theme.id, theme.bridge,
                         kBridgeVersion[0], kBridgeVersion[1], kBridgeVersion[2]);
                return false;
            }
            return true;
        }

        std::string readPreview(const Json &manifest, const std::string &themeId) {
            const std::string preview = jsonString(manifest, "preview");
            if (preview.empty() || isInsideTheme(preview))
                return preview;
            LOG_WARN("theme {} preview {} points outside the theme", themeId, preview);
            return std::string();
        }

        std::optional<AudioFile> readAudioFile(const Json &entry) {
            if (!entry.is_object())
                return std::nullopt;

            AudioFile audio;
            audio.file = jsonString(entry, "file");
            if (!isInsideTheme(audio.file))
                return std::nullopt;
            audio.gain = jsonFloat(entry, "gain", 1.0f);
            audio.loop = jsonBool(entry, "loop", false);
            return audio;
        }

        AudioTable readAudioTable(const Json &manifest, const char *section, const std::string &themeId) {
            AudioTable table;
            const Json *audio = jsonObject(manifest, "audio");
            const Json *entries = audio ? jsonObject(*audio, section) : nullptr;
            if (!entries)
                return table;

            for (const auto &item: entries->items()) {
                std::optional<AudioFile> file = readAudioFile(item.value());
                if (!file) {
                    LOG_WARN("theme {} has an invalid audio.{}.{} entry", themeId, section, item.key());
                    continue;
                }
                table.emplace(item.key(), std::move(*file));
            }
            return table;
        }
    }

    bool isInsideTheme(std::string_view relPath) {
        if (relPath.empty())
            return false;
        const fs::path path = pathFromUtf8(relPath);
        if (path.has_root_name() || path.has_root_directory())
            return false;
        return std::none_of(path.begin(), path.end(), [](const fs::path &part) { return part == ".."; });
    }

    std::optional<Theme> readManifest(const fs::path &root) {
        std::error_code ec;
        if (!fs::is_regular_file(root / kManifest, ec))
            return std::nullopt;

        if (!fs::is_regular_file(root / kBundle, ec)) {
            LOG_WARN("theme at {} has no {}", root.string(), kBundle);
            return std::nullopt;
        }

        const Json manifest = readJson(root / kManifest);
        if (!manifest.is_object()) {
            LOG_WARN("theme at {} has an unreadable {}", root.string(), kManifest);
            return std::nullopt;
        }

        Theme theme;
        theme.id = jsonString(manifest, "id");
        if (!isValidId(theme.id)) {
            LOG_WARN("theme at {} has an invalid id \"{}\"", root.string(), theme.id);
            return std::nullopt;
        }

        theme.bridge = readBridge(manifest);
        if (!supportsBridge(theme))
            return std::nullopt;

        theme.name = jsonString(manifest, "name");
        if (theme.name.empty())
            theme.name = theme.id;
        theme.author = jsonString(manifest, "author");
        theme.version = jsonString(manifest, "version");
        theme.description = jsonString(manifest, "description");
        theme.preview = readPreview(manifest, theme.id);
        theme.root = root;

        if (!theme.preview.empty()) {
            const fs::path previewFile = root / pathFromUtf8(theme.preview);
            int w = 0, h = 0, comp = 0;
            if (stbi_info(previewFile.string().c_str(), &w, &h, &comp) && w > 0 && h > 0) {
                theme.previewWidth = w;
                theme.previewHeight = h;
            }
        }

        theme.tracks = readAudioTable(manifest, "tracks", theme.id);
        theme.sounds = readAudioTable(manifest, "sounds", theme.id);
        return theme;
    }
}
