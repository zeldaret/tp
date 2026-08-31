#include "cr/boot/assets/setup.hpp"
#include "cr/boot/assets/asset_factory.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/service_locator.hpp"
#include "cr/platform/iplatform.hpp"
#include "cr/utility/log.hpp"
#include "cr/utility/region_format.hpp"

#include "gcesfa/gcesfa.hpp"
#include "gcesfa/logger.hpp"
#include "gcesfa/progress.hpp"
#include "gcesfa/search/search.hpp"

#include <siphon.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

CR_FILENAME_LOGGER();

namespace {

bool dataExists() {
    const std::filesystem::path dataPath =
        Paths::UserDirFolder(Config::paths.game_folder);

    if (!std::filesystem::exists(dataPath)) {
        return false;
    }

    return std::filesystem::directory_iterator(dataPath) !=
           std::filesystem::directory_iterator();
}

bool siphonExtract(const char* path, const std::string& root, cr::platform::IPlatform& platform) {
    LOG_INFO("Extracting GameCube disc image: {}", path);
    SiphonError err = siphon_disc_extract(
        path, root.c_str(), REGIONS, NUM_REGIONS,
        [](void*, const char* msg) { LOG_INFO("[siphon] {}", msg); }, nullptr);

    if (err != SIPHON_OK) {
        LOG_INFO("Disc extraction failed with code {}", (int)err);
        platform.ShowSimpleMessageBox(
            cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
            "Extraction Failed",
            "Failed to extract the game disc image.",
            nullptr);
        return false;
    }

    LOG_INFO("Asset extraction complete.");
    return true;
}

void gcesfaLog(gcesfa::LogLevel level, std::string_view msg) {
    switch (level) {
        case gcesfa::LogLevel::Debug:
            LOG_DEBUG("{}", msg);
            break;
        case gcesfa::LogLevel::Info:
            LOG_INFO("{}", msg);
            break;
        case gcesfa::LogLevel::Warning:
            LOG_WARN("{}", msg);
            break;
        case gcesfa::LogLevel::Error:
            LOG_ERROR("{}", msg);
            break;
    }
}

bool runGCESFA(const std::filesystem::path& dir) {
    gcesfa::setLogger(gcesfaLog);
    auto registry = esfa::interface::Registry{};
    gcesfa::RegisterDefaultFormats(registry);

    gcesfa::search::SearchConfig searchConfig;
    searchConfig.match = [](const std::filesystem::path&) -> gcesfa::search::matchResult {
        return {false, ""};
    };

    auto catalog = gcesfa::BuildAssetCatalog(registry, dir, searchConfig);

    try {
        gcesfa::SwapAssets(registry, dir, catalog);
        return true;
    } catch (const std::exception& e) {
        const auto progress = gcesfa::IsSwapped(dir);
        LOG_ERROR("gcesfa swap failed on '{}': {}",
            progress.failedOn.empty() ? "<unknown>" : progress.failedOn.string(),
            e.what());
        return false;
    } catch (...) {
        const auto progress = gcesfa::IsSwapped(dir);
        LOG_ERROR("gcesfa swap failed on '{}': unknown error (not derived from std::exception)",
            progress.failedOn.empty() ? "<unknown>" : progress.failedOn.string());
        return false;
    }
}

} // namespace

bool cr::boot::assets::IsValidDiscImage(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        return false;
    }

    char id[6];
    const size_t r = fread(id, 1, sizeof(id), f);
    fclose(f);
    if (r < sizeof(id)) {
        return false;
    }

    for (auto& magic : IMAGE_FORMATS) {
        if (memcmp(id, magic.data(), magic.size()) == 0) {
            return true;
        }
    }
    for (auto& discId : RAW_DISC_IDS) {
        if (memcmp(id, discId.data(), discId.size()) == 0) {
            return true;
        }
    }
    return false;
}

bool cr::assets::setup(const std::string& disc_location) {
    cr::platform::IPlatform* platform = cr::core::service_locator::GetPlatform();
    if (!platform) {
        LOG_ERROR("Asset setup requires a platform.");
        return false;
    }

    auto source = cr::boot::assets::CreateAssetSource(*platform);
    if (!source->EnsureDataDirectory()) {
        return false;
    }

    const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);

    if (dataExists()) {
        LOG_INFO("Game data found at: {}", extractRoot.string());
        if (!runGCESFA(extractRoot)) {
            return false;
        }
        Config::WriteConfig();
        return true;
    }

    std::string isoPath = disc_location;
    if (isoPath.empty()) {
        if (!source->AcquireDiscImage(isoPath)) {
            return false;
        }
    } else if (!cr::boot::assets::IsValidDiscImage(isoPath.c_str())) {
        LOG_INFO("Invalid disc location: {}", isoPath);
        return false;
    }

    if (!siphonExtract(isoPath.c_str(), extractRoot.string(), *platform)) {
        return false;
    }
    if (!runGCESFA(extractRoot)) {
        return false;
    }

    Config::WriteConfig();
    return true;
}
