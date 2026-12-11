#include "cr/modbrowser/api.hpp"
#include "cr/net/http.hpp"

#include <nlohmann/json.hpp>

#include <cctype>
#include <cstdio>

namespace cr::modbrowser {
    namespace {
        using Json = nlohmann::json;

        constexpr std::size_t codeMinLength = 4;
        constexpr std::size_t codeMaxLength = 12;
        constexpr const char *modUnavailable = "This mod isn't available.";

        std::string percentEncode(const std::string &text) {
            std::string encoded;
            for (const unsigned char character: text) {
                if (std::isalnum(character) || character == '-' || character == '_' || character == '.' || character == '~') {
                    encoded.push_back(static_cast<char>(character));
                } else {
                    char escape[4];
                    std::snprintf(escape, sizeof(escape), "%%%02X", character);
                    encoded += escape;
                }
            }
            return encoded;
        }

        std::string normalizeCode(const std::string &code) {
            std::string normalized;
            for (const unsigned char character: code) {
                if (std::isalnum(character))
                    normalized.push_back(static_cast<char>(std::toupper(character)));
            }
            return normalized;
        }

        std::string jsonString(const Json &object, const char *key) {
            const auto it = object.find(key);
            return it != object.end() && it->is_string() ? it->get<std::string>() : std::string();
        }

        std::uint64_t jsonCount(const Json &object, const char *key) {
            const auto it = object.find(key);
            return it != object.end() && it->is_number_unsigned() ? it->get<std::uint64_t>() : 0;
        }

        bool jsonFlag(const Json &object, const char *key) {
            const auto it = object.find(key);
            return it != object.end() && it->is_boolean() && it->get<bool>();
        }

        const Json &jsonChild(const Json &object, const char *key) {
            static const Json empty = Json::object();
            const auto it = object.find(key);
            return it != object.end() && it->is_object() ? *it : empty;
        }

        std::vector<std::string> jsonStrings(const Json &object, const char *key) {
            std::vector<std::string> strings;
            const auto it = object.find(key);
            if (it == object.end() || !it->is_array())
                return strings;
            for (const Json &item: *it) {
                if (item.is_string())
                    strings.push_back(item.get<std::string>());
            }
            return strings;
        }

        std::vector<std::string> labelNames(const Json &object) {
            std::vector<std::string> names;
            const auto it = object.find("labels");
            if (it == object.end() || !it->is_array())
                return names;
            for (const Json &label: *it) {
                if (label.is_object())
                    names.push_back(jsonString(label, "name"));
            }
            return names;
        }

        bool requestJson(const std::string &path, bool post, Json &document, std::string &error, const char *refusal = nullptr) {
            const std::string url = std::string(siteUrl) + path;
            const net::Response response = post ? net::post(url) : net::get(url);
            if (!response.error.empty()) {
                error = response.error;
                return false;
            }

            document = Json::parse(response.body, nullptr, false);
            if (response.status == 200 && document.is_object())
                return true;

            const std::string message = jsonString(jsonChild(document, "error"), "message");
            if (refusal)
                error = refusal;
            else
                error = message.empty() ? "the mod site answered with status " + std::to_string(response.status) : message;
            return false;
        }

        MediaImage readImage(const Json &object) {
            return {jsonString(object, "url"), static_cast<int>(jsonCount(object, "width")), static_cast<int>(jsonCount(object, "height"))};
        }

        std::vector<MediaImage> readImages(const Json &object, const char *key) {
            std::vector<MediaImage> images;
            const auto it = object.find(key);
            if (it == object.end() || !it->is_array())
                return images;
            for (const Json &item: *it) {
                if (item.is_object() && !jsonString(item, "url").empty())
                    images.push_back(readImage(item));
            }
            return images;
        }

        ModSummary readSummary(const Json &object) {
            ModSummary mod;
            mod.slug = jsonString(object, "slug");
            mod.name = jsonString(object, "name");
            mod.summary = jsonString(object, "summary");
            mod.author = jsonString(jsonChild(object, "author"), "displayName");
            mod.category = jsonString(jsonChild(object, "category"), "name");
            mod.labels = labelNames(object);
            mod.latestVersion = jsonString(jsonChild(object, "latestVersion"), "version");
            mod.gameCode = jsonString(object, "gameCode");
            mod.cover = readImage(jsonChild(object, "cover"));
            mod.updatedAt = jsonString(object, "updatedAt");
            mod.downloads = jsonCount(jsonChild(object, "stats"), "downloads");
            mod.likes = jsonCount(jsonChild(object, "stats"), "likes");
            mod.adult = jsonFlag(object, "adult");
            mod.official = jsonFlag(object, "official");
            return mod;
        }

        std::vector<ModVersion> readVersions(const Json &object) {
            std::vector<ModVersion> versions;
            const auto it = object.find("versions");
            if (it == object.end() || !it->is_array())
                return versions;
            for (const Json &item: *it) {
                if (!item.is_object() || jsonString(item, "status") != "published")
                    continue;
                ModVersion version;
                version.version = jsonString(item, "version");
                version.releasedAt = jsonString(item, "releasedAt");
                version.changelog = jsonStrings(item, "changelog");
                version.fileName = jsonString(item, "fileName");
                version.fileSize = jsonCount(item, "fileSize");
                version.gameVersion = jsonString(item, "gameVersion");
                versions.push_back(std::move(version));
            }
            return versions;
        }

        std::string joinedLabels(const std::vector<std::string> &labels) {
            std::string joined;
            for (const std::string &label: labels)
                joined += (joined.empty() ? "" : ",") + percentEncode(label);
            return joined;
        }

        std::string pageQuery(const Query &query) {
            std::string path = "/api/mods?page=" + std::to_string(query.page) + "&perPage=" + std::to_string(query.perPage);
            if (!query.text.empty())
                path += "&q=" + percentEncode(query.text);
            if (!query.category.empty())
                path += "&category=" + percentEncode(query.category);
            if (!query.labels.empty())
                path += "&labels=" + joinedLabels(query.labels);
            if (query.official)
                path += "&official=1";
            if (!query.sort.empty())
                path += "&sort=" + percentEncode(query.sort);
            return path;
        }

        bool fetchFilterOptions(const char *path, std::vector<FilterOption> &options, std::string &error) {
            Json document;
            if (!requestJson(path, false, document, error))
                return false;

            options.clear();
            const auto data = document.find("data");
            if (data == document.end() || !data->is_array())
                return true;
            for (const Json &item: *data) {
                if (item.is_object())
                    options.push_back({jsonString(item, "slug"), jsonString(item, "name"), static_cast<int>(jsonCount(item, "modCount"))});
            }
            return true;
        }
    }

    std::string modPageUrl(const std::string &slug) {
        return std::string(siteUrl) + "/mods/" + percentEncode(slug);
    }

    std::string imageUrl(const std::string &mediaUrl, int width) {
        return std::string(siteUrl) + "/_next/image?url=" + percentEncode(mediaUrl) + "&w=" + std::to_string(width) + "&q=75";
    }

    bool fetchPage(const Query &query, Page &page, std::string &error) {
        Json document;
        if (!requestJson(pageQuery(query), false, document, error))
            return false;

        page = {};
        const auto data = document.find("data");
        if (data != document.end() && data->is_array()) {
            for (const Json &item: *data) {
                if (item.is_object())
                    page.mods.push_back(readSummary(item));
            }
        }

        const Json &meta = jsonChild(document, "meta");
        page.page = static_cast<int>(jsonCount(meta, "page"));
        page.totalPages = static_cast<int>(jsonCount(meta, "totalPages"));
        page.total = static_cast<int>(jsonCount(meta, "total"));
        return true;
    }

    bool fetchCategories(std::vector<FilterOption> &categories, std::string &error) {
        return fetchFilterOptions("/api/categories", categories, error);
    }

    bool fetchLabels(std::vector<FilterOption> &labels, std::string &error) {
        return fetchFilterOptions("/api/labels", labels, error);
    }

    bool fetchMod(const std::string &slug, ModDetail &mod, std::string &error) {
        Json document;
        if (!requestJson("/api/mods/" + percentEncode(slug), false, document, error, modUnavailable))
            return false;

        mod.summary = readSummary(document);
        mod.description = jsonStrings(document, "description");
        mod.requirements = jsonStrings(document, "requirements");
        mod.gallery = readImages(document, "gallery");
        if (!mod.summary.cover.url.empty())
            mod.gallery.insert(mod.gallery.begin(), mod.summary.cover);
        mod.createdAt = jsonString(document, "createdAt");
        mod.views = jsonCount(jsonChild(document, "stats"), "views");
        mod.versions = readVersions(document);
        mod.license = jsonString(document, "license");
        mod.sourceUrl = jsonString(document, "sourceUrl");
        return true;
    }

    bool resolveCode(const std::string &code, std::string &slug, std::string &error) {
        const std::string normalized = normalizeCode(code);
        if (normalized.size() < codeMinLength || normalized.size() > codeMaxLength) {
            error = "codes are letters and numbers, like K7Q-2XP";
            return false;
        }

        Json document;
        if (!requestJson("/api/codes/" + normalized, false, document, error))
            return false;

        slug = jsonString(document, "slug");
        if (slug.empty())
            error = "no mod uses this code";
        return !slug.empty();
    }

    bool fetchDownloadUrl(const std::string &slug, const std::string &version, std::string &url, std::string &error) {
        Json document;
        if (!requestJson("/api/mods/" + percentEncode(slug) + "/versions/" + percentEncode(version) + "/download", true, document, error, modUnavailable))
            return false;

        url = jsonString(document, "url");
        if (url.empty())
            error = "the mod site did not return a download link";
        return !url.empty();
    }
}
