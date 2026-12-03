#include "cr/updater/releases.hpp"
#include "cr/core/version.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>

namespace cr::updater {
    namespace {
        using Json = nlohmann::json;

#if defined(_WIN64)
        constexpr const char *assetPrefix = "CR.Win64.";
#elif defined(_WIN32)
        constexpr const char *assetPrefix = "CR.Win32.";
#elif PLATFORM_ANDROID
        constexpr const char *assetPrefix = "CR.Android.";
#elif PLATFORM_IOS
        constexpr const char *assetPrefix = "CR.iOS.";
#elif defined(__APPLE__)
        constexpr const char *assetPrefix = "CR.MacOS.";
#elif defined(__SWITCH__)
        constexpr const char *assetPrefix = "CR.Switch.";
#else
        constexpr const char *assetPrefix = "CR.Linux.";
#endif

        std::string text(const Json &object, const char *key) {
            const auto found = object.find(key);
            return found != object.end() && found->is_string() ? found->get<std::string>() : std::string();
        }

        bool isTestBuild(const std::string &tag) {
            return tag.find('-') != std::string::npos;
        }

        Release readRelease(const Json &entry) {
            Release release;
            release.version = text(entry, "tag_name");
            if (!release.version.empty() && (release.version.front() == 'v' || release.version.front() == 'V'))
                release.version.erase(0, 1);
            release.name = text(entry, "name");
            if (release.name.empty())
                release.name = release.version;
            release.notes = text(entry, "body");
            release.published = text(entry, "published_at");
            release.pageUrl = text(entry, "html_url");

            for (const Json &asset: entry.value("assets", Json::array())) {
                if (!text(asset, "name").starts_with(assetPrefix))
                    continue;
                release.assetUrl = text(asset, "browser_download_url");
                release.size = asset.value("size", std::uint64_t{0});
                const std::string digest = text(asset, "digest");
                if (digest.starts_with("sha256:"))
                    release.sha256 = digest.substr(7);
                break;
            }
            return release;
        }

        bool newerFirst(const Release &first, const Release &second) {
            return version::parse(first.version) > version::parse(second.version);
        }
    }

    bool isNewer(const std::string &candidate, const std::string &current) {
        return version::parse(candidate) > version::parse(current);
    }

    std::vector<Release> parseReleases(const std::string &json) {
        const Json document = Json::parse(json, nullptr, false);
        std::vector<Release> releases;
        if (!document.is_array())
            return releases;

        for (const Json &entry: document) {
            if (!entry.is_object() || entry.value("draft", false))
                continue;
            Release release = readRelease(entry);
            if (isTestBuild(release.version) || !version::isValid(version::parse(release.version)))
                continue;
            releases.push_back(std::move(release));
        }

        std::sort(releases.begin(), releases.end(), newerFirst);
        return releases;
    }
}
