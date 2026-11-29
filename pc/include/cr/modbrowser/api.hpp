#ifndef CR_MODBROWSER_API_HPP
#define CR_MODBROWSER_API_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace cr::modbrowser {
    inline constexpr const char *siteUrl = "https://preview.couragereborn.com";

    struct FilterOption {
        std::string slug;
        std::string name;
        int modCount = 0;
    };

    struct MediaImage {
        std::string url;
        int width = 0;
        int height = 0;
    };

    struct ModSummary {
        std::string slug;
        std::string name;
        std::string summary;
        std::string author;
        std::string category;
        std::vector<std::string> labels;
        std::string latestVersion;
        std::string gameCode;
        MediaImage cover;
        std::string updatedAt;
        std::uint64_t downloads = 0;
        std::uint64_t likes = 0;
        bool adult = false;
        bool official = false;
    };

    struct ModVersion {
        std::string version;
        std::string releasedAt;
        std::vector<std::string> changelog;
        std::string fileName;
        std::uint64_t fileSize = 0;
        std::string gameVersion;
    };

    struct ModDetail {
        ModSummary summary;
        std::vector<std::string> description;
        std::vector<std::string> requirements;
        std::vector<MediaImage> gallery;
        std::vector<ModVersion> versions;
        std::string license;
        std::string sourceUrl;
        std::string createdAt;
        std::uint64_t views = 0;
    };

    struct Query {
        std::string text;
        std::string category;
        std::vector<std::string> labels;
        bool official = false;
        std::string sort;
        int page = 1;
        int perPage = 12;

        bool operator==(const Query &other) const = default;
    };

    struct Page {
        std::vector<ModSummary> mods;
        int page = 1;
        int totalPages = 1;
        int total = 0;
    };

    std::string modPageUrl(const std::string &slug);

    std::string imageUrl(const std::string &mediaUrl, int width);

    bool fetchPage(const Query &query, Page &page, std::string &error);

    bool fetchCategories(std::vector<FilterOption> &categories, std::string &error);

    bool fetchLabels(std::vector<FilterOption> &labels, std::string &error);

    bool fetchMod(const std::string &slug, ModDetail &mod, std::string &error);

    bool resolveCode(const std::string &code, std::string &slug, std::string &error);

    bool fetchDownloadUrl(const std::string &slug, const std::string &version, std::string &url, std::string &error);
}

#endif
