#include "cr/boot/assets/setup.hpp"
#include "cr/boot/assets/asset_factory.hpp"
#include "cr/boot/assets/dvd_provider.hpp"
#include "cr/boot/assets/formats/dat.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/game_version.hpp"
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

#ifdef __SWITCH__
extern "C" {
#include <switch/result.h>
#include <switch/runtime/devices/fs_dev.h>
}
#endif

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <atomic>
#include <chrono>
#include <thread>

CR_FILENAME_LOGGER();

esfa::interface::Registry cr::assets::registry{};

namespace {

constexpr int kSwapSchemaVersion = gcesfa::kSwapSchemaVersion;

bool dataExists() {
    const std::filesystem::path dataPath =
        Paths::UserDirFolder(Config::paths.game_folder);

    if (!std::filesystem::exists(dataPath)) {
        return false;
    }

    return std::filesystem::directory_iterator(dataPath) !=
           std::filesystem::directory_iterator();
}

std::filesystem::path partialDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_partial");
}

bool removeTree(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec)) {
        return true;
    }

#ifdef __SWITCH__
    const Result result = fsdevDeleteDirectoryRecursively(dir.string().c_str());
    if (R_FAILED(result)) {
        LOG_ERROR("Failed to remove {}: {:#x}", dir.string(), result);
        return false;
    }
#else
    std::filesystem::remove_all(dir, ec);
    if (ec) {
        LOG_ERROR("Failed to remove {}: {}", dir.string(), ec.message());
        return false;
    }
#endif
    return true;
}

bool replaceWithPartial(const std::filesystem::path& root) {
    if (!removeTree(root)) {
        return false;
    }

    std::error_code ec;
    std::filesystem::rename(partialDir(), root, ec);
    if (ec) {
        LOG_ERROR("Failed to move game data to {}: {}", root.string(), ec.message());
        return false;
    }
    return true;
}

void siphonLog(void* userdata, const char* msg) {
    LOG_INFO("[siphon] {}", msg);

    const auto& report = *static_cast<cr::assets::InstallReport*>(userdata);
    int done = 0;
    int total = 0;
    if (report && std::sscanf(msg, "extract progress: %d/%d", &done, &total) == 2) {
        report(cr::assets::InstallStage::Extracting, done, total);
    }
}

cr::assets::InstallError installError(SiphonError err) {
    switch (err) {
        case SIPHON_OK:
            return cr::assets::InstallError::None;
        case SIPHON_ERR_ID_MISMATCH:
            return cr::assets::InstallError::WrongDisc;
        case SIPHON_ERR_FORMAT:
            return cr::assets::InstallError::Format;
        case SIPHON_ERR_CORRUPT:
            return cr::assets::InstallError::Corrupt;
        default:
            return cr::assets::InstallError::Read;
    }
}

cr::assets::InstallError siphonExtract(const char* path, const std::filesystem::path& root, const cr::assets::InstallReport& report) {
    LOG_INFO("Extracting GameCube disc image: {}", path);

    const auto partial = partialDir();
    if (!removeTree(partial)) {
        return cr::assets::InstallError::Read;
    }

    cr::assets::InstallReport progress = report;
    const SiphonError err = siphon_disc_extract(
        path, partial.string().c_str(), REGIONS, NUM_REGIONS, siphonLog, &progress);

    if (err != SIPHON_OK) {
        LOG_INFO("Disc extraction failed with code {}", (int)err);
        removeTree(partial);
        return installError(err);
    }

    if (!replaceWithPartial(root)) {
        return cr::assets::InstallError::Read;
    }

    LOG_INFO("Asset extraction complete.");
    return cr::assets::InstallError::None;
}

void gcesfaLog(gcesfa::LogLevel level, std::string_view msg) {
    switch (level) {
        case gcesfa::LogLevel::Debug:
            if (Config::meta.verbose_logging.value) {
                LOG_DEBUG("{}", msg);
            }
            break;
        case gcesfa::LogLevel::Info:
            if (Config::meta.verbose_logging.value) {
                LOG_INFO("{}", msg);
            }
            break;
        case gcesfa::LogLevel::Warning:
            LOG_WARN("{}", msg);
            break;
        case gcesfa::LogLevel::Error:
            LOG_ERROR("{}", msg);
            break;
    }
}

std::filesystem::path schemaFile(const std::filesystem::path& dir) {
    return dir / ".gcesfa_schema";
}

int readSwapSchema(const std::filesystem::path& dir) {
    std::ifstream in(schemaFile(dir));
    int version = 0;
    if (in) {
        in >> version;
    }
    return version;
}

void writeSwapSchema(const std::filesystem::path& dir) {
    std::ofstream out(schemaFile(dir), std::ios::trunc);
    if (out) {
        out << kSwapSchemaVersion << '\n';
    } else {
        LOG_ERROR("Failed to write swap schema file: {}", schemaFile(dir).string());
    }
}

bool swapSchemaCurrent(const std::filesystem::path& dir) {
    if (gcesfa::IsSwapped(dir).status == gcesfa::SwapStatus::NotStarted) {
        return true;
    }
    return readSwapSchema(dir) == kSwapSchemaVersion;
}

std::filesystem::path masterDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_master");
}

bool isSupportedGameId(const char* gameId) {
    for (size_t i = 0; i < NUM_REGIONS; i++) {
        if (std::strncmp(gameId, REGIONS[i], 6) == 0) {
            return true;
        }
    }
    return false;
}

bool installedDiscMatches(const std::filesystem::path& dir, const std::string& isoPath) {
    if (!cr::boot::assets::IsValidDiscImage(isoPath.c_str())) {
        return true;
    }

    cr::game::DiscIdentity installed{};
    if (!cr::game::ReadDiscIdentity(dir, installed)) {
        LOG_WARN("Installed game data at {} has no readable disc header! "
                 "discarding it and reextracting from {}.", dir.string(), isoPath);
        return false;
    }

    SiphonDiscInfo info{};
    const SiphonError err = siphon_disc_inspect(
        isoPath.c_str(), &info,
        [](void*, const char* msg) { LOG_INFO("[siphon] {}", msg); }, nullptr);

    if (err != SIPHON_OK) {
        LOG_WARN("Could not identify {} (code {}); keeping the installed game data",
                 isoPath, static_cast<int>(err));
        return true;
    }

    if (!isSupportedGameId(info.game_id)) {
        LOG_WARN("{} is {}, which is not a supported Twilight Princess disc "
                 "keeping the installed game data.", isoPath, info.game_id);
        return true;
    }

    char installedId[7];
    std::snprintf(installedId, sizeof(installedId), "%s%s", installed.gameCode, installed.makerCode);

    if (std::strncmp(installedId, info.game_id, 6) == 0) {
        return true;
    }

    LOG_INFO("Installed game data is {} but {} is {}. reextracting.",
             installedId, isoPath, info.game_id);
    return false;
}

bool discardInstalledData(const std::filesystem::path& dir) {
    return removeTree(dir) && removeTree(masterDir());
}

bool restoreFromMaster(const std::filesystem::path& dir) {
    const auto master = masterDir();
    std::error_code ec;
    if (!std::filesystem::exists(master, ec)) return false;
    if (std::filesystem::directory_iterator(master, ec) == std::filesystem::directory_iterator()) return false;

    LOG_INFO("Restoring game data from pristine copy at {}", master.string());
    const auto partial = partialDir();
    if (!removeTree(partial)) return false;

    std::filesystem::copy(master, partial, std::filesystem::copy_options::recursive, ec);
    if (ec) {
        LOG_ERROR("Failed to restore from pristine copy: {}", ec.message());
        removeTree(partial);
        return false;
    }
    return replaceWithPartial(dir);
}

void saveMaster(const std::filesystem::path& dir) {
#if PLATFORM_IOS || PLATFORM_ANDROID || defined(__SWITCH__)
    (void)dir;
#else
    const auto master = masterDir();
    std::error_code ec;
    if (std::filesystem::exists(master, ec)) return;

    LOG_INFO("Saving pristine copy of extracted game data to {}", master.string());
    std::filesystem::copy(dir, master, std::filesystem::copy_options::recursive, ec);
    if (ec) LOG_ERROR("Failed to save pristine copy: {}", ec.message());
#endif
}

std::string setupFailure;

std::string conversionFailedMessage(const std::filesystem::path& dir) {
    return "Converting the game assets in\n" + dir.string() + "\nfailed. See the log for details.";
}

bool swapCatalog(const std::filesystem::path& dir, const std::vector<esfa::interface::AssetMeta>& catalog) {
    try {
        gcesfa::SwapAssets(cr::assets::registry, dir, catalog);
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

void registerFormats() {
    static bool registered = false;
    if (registered) return;
    gcesfa::setLogger(gcesfaLog);
    gcesfa::RegisterDefaultFormats(cr::assets::registry);
    cr::assets::RegisterDat(cr::assets::registry);
    registered = true;
}

bool runGCESFA(const std::filesystem::path& dir, cr::boot::assets::IAssetSource& source) {
    registerFormats();

    if (gcesfa::IsSwapped(dir).status == gcesfa::SwapStatus::Complete) {
        return true;
    }

    source.ShowConversionProgress(0, 0);

    gcesfa::search::SearchConfig searchConfig;
    searchConfig.match = [](const std::filesystem::path&) -> gcesfa::search::matchResult {
        return {false, ""};
    };

    auto catalog = gcesfa::BuildAssetCatalog(cr::assets::registry, dir, searchConfig);

    std::atomic<bool> swapping = true;
    std::thread progressReporter([&source, &swapping, total = catalog.size()]() {
        while (swapping) {
            source.ShowConversionProgress(gcesfa::ProgressTracker::Instance().GetProgress().processed, total);
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    });

    const bool swapped = swapCatalog(dir, catalog);

    swapping = false;
    progressReporter.join();
    source.HideConversionProgress();
    return swapped;
}

} // namespace

#if defined(__ANDROID__) || defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {
FILE* discFOpen(const char* path) {
    if (!path) return nullptr;
#if defined(__ANDROID__) || defined(__linux__) || defined(__APPLE__)
    if (strncmp(path, "fd:", 3) == 0) {
        int fd = atoi(path + 3);
        if (fd < 0) return nullptr;
        int dupfd = dup(fd);
        if (dupfd < 0) return nullptr;
        FILE* f = fdopen(dupfd, "rb");
        if (!f) { close(dupfd); return nullptr; }
        rewind(f);
        return f;
    }
#endif
    return fopen(path, "rb");
}
}

bool cr::boot::assets::IsValidDiscImage(const char* path) {
    FILE* f = discFOpen(path);
    if (!f) {
        return false;
    }

    char id[6];
    const size_t r = fread(id, 1, sizeof(id), f);
    fclose(f);
    if (r < sizeof(id)) {
        LOG_ERROR("Disc image is too small to identify: {}", path);
        return false;
    }

    for (const auto& format : IMAGE_FORMATS) {
        if (memcmp(id, format.magic.data(), format.magic.size()) != 0) {
            continue;
        }
        if (!format.supported) {
            LOG_ERROR("{} disc images are not supported. Convert '{}' to ISO or RVZ first.",
                      format.name, path);
            return false;
        }
        return true;
    }

    for (const auto& discId : RAW_DISC_IDS) {
        if (memcmp(id, discId.data(), discId.size()) == 0) {
            return true;
        }
    }

    LOG_ERROR("'{}' is not a recognised Twilight Princess disc image.", path);
    return false;
}

namespace {
bool convertInstalled(const std::filesystem::path& dir, cr::boot::assets::IAssetSource& source) {
    LOG_INFO("Game data found at: {}", dir.string());
    if (!runGCESFA(dir, source)) {
        setupFailure = conversionFailedMessage(dir);
        return false;
    }
    writeSwapSchema(dir);
    Config::WriteConfig();
    return true;
}

cr::assets::InstallError installFrom(const std::string& isoPath, const cr::assets::InstallReport& report,
                                     cr::boot::assets::IAssetSource& source) {
    using cr::assets::InstallError;
    using cr::assets::InstallStage;

    registerFormats();

    const int mode = Config::paths.asset_source_mode.value;
    std::error_code dirEc;
    const bool isDir = std::filesystem::is_directory(isoPath, dirEc) && !dirEc;

    if (isDir) {
        if (mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED) {
            Config::paths.disc_path.value = isoPath;
            cr::assets::dvd::mountExtractedUnswapped(isoPath);
            return InstallError::None;
        }

        const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);
        std::error_code eqEc;
        if (!std::filesystem::equivalent(isoPath, extractRoot, eqEc) || eqEc) {
            std::error_code cpEc;
            std::filesystem::remove_all(extractRoot, cpEc);
            std::filesystem::copy(isoPath, extractRoot, std::filesystem::copy_options::recursive, cpEc);
            if (cpEc) {
                LOG_ERROR("Failed to copy extracted assets from '{}': {}", isoPath, cpEc.message());
                setupFailure = "Failed to copy extracted assets from:\n" + isoPath;
                return InstallError::Read;
            }
        }

        cr::assets::dvd::unmount();
        if (report) {
            report(InstallStage::Converting, 0, 0);
        }
        if (!runGCESFA(extractRoot, source)) {
            setupFailure = conversionFailedMessage(extractRoot);
            return InstallError::Convert;
        }
        writeSwapSchema(extractRoot);
        return InstallError::None;
    }

    if (!cr::boot::assets::IsValidDiscImage(isoPath.c_str())) {
        LOG_INFO("Invalid disc location: {}", isoPath);
        setupFailure = "'" + isoPath + "' is not a valid Twilight Princess disc image.";
        return InstallError::NotDisc;
    }

    if (mode == AssetSourceMode::ASSET_SOURCE_DISC_IMAGE) {
        if (!cr::assets::dvd::mountDiscImage(isoPath)) {
            setupFailure = "Failed to mount disc image:\n" + isoPath;
            return InstallError::Read;
        }
        Config::paths.disc_path.value = isoPath;
        return InstallError::None;
    }

    const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);

    const InstallError extracted = siphonExtract(isoPath.c_str(), extractRoot, report);
    if (extracted != InstallError::None) {
        setupFailure = "Extracting the disc image failed:\n" + isoPath;
        return extracted;
    }

    if (mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED) {
        cr::assets::dvd::mountExtractedUnswapped();
        return InstallError::None;
    }

    cr::assets::dvd::unmount();
    saveMaster(extractRoot);

    if (report) {
        report(InstallStage::Converting, 0, 0);
    }
    if (!runGCESFA(extractRoot, source)) {
        setupFailure = conversionFailedMessage(extractRoot);
        return InstallError::Convert;
    }

    writeSwapSchema(extractRoot);
    return InstallError::None;
}
}

const std::string& cr::assets::failureReason() {
    return setupFailure;
}

cr::assets::Readiness cr::assets::prepare(const std::string& disc_location) {
    cr::platform::IPlatform* platform = cr::core::service_locator::GetPlatform();
    if (!platform) {
        LOG_ERROR("Asset setup requires a platform.");
        return Readiness::Failed;
    }

    auto source = cr::boot::assets::CreateAssetSource(*platform);
    if (!source->EnsureDataDirectory()) {
        return Readiness::Failed;
    }

    registerFormats();

    const int mode = Config::paths.asset_source_mode.value;

    if (mode == AssetSourceMode::ASSET_SOURCE_DISC_IMAGE) {
        const std::string isoPath = !disc_location.empty() ? disc_location : Config::paths.disc_path.value;
        if (isoPath.empty() || !cr::boot::assets::IsValidDiscImage(isoPath.c_str())) {
            return Readiness::NeedsDisc;
        }
        if (!cr::assets::dvd::mountDiscImage(isoPath)) {
            setupFailure = "Failed to mount disc image:\n" + isoPath;
            return Readiness::Failed;
        }
        if (Config::paths.disc_path.value != isoPath) {
            Config::paths.disc_path.value = isoPath;
            Config::WriteConfig();
        }
        return Readiness::Ready;
    }

    const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);

    if (dataExists() && !disc_location.empty() &&
        !installedDiscMatches(extractRoot, disc_location)) {
        if (!discardInstalledData(extractRoot)) {
            return Readiness::Failed;
        }
    }

    if (mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED) {
        const std::string configuredPath = !disc_location.empty() ? disc_location : Config::paths.disc_path.value;
        std::error_code ec;
        if (!configuredPath.empty() && std::filesystem::is_directory(configuredPath, ec) && !ec) {
            cr::assets::dvd::mountExtractedUnswapped(configuredPath);
            return Readiness::Ready;
        }
        if (dataExists()) {
            cr::assets::dvd::mountExtractedUnswapped();
            return Readiness::Ready;
        }
        return Readiness::NeedsDisc;
    }

    cr::assets::dvd::unmount();

    if (dataExists()) {
        if (swapSchemaCurrent(extractRoot)) {
            return convertInstalled(extractRoot, *source) ? Readiness::Ready : Readiness::Failed;
        }

        LOG_INFO("Game data at {} was converted by an older gcesfa "
                 "(schema {} vs current {}); reconverting from pristine data",
                 extractRoot.string(), readSwapSchema(extractRoot), kSwapSchemaVersion);
    }

    if (restoreFromMaster(extractRoot)) {
        return convertInstalled(extractRoot, *source) ? Readiness::Ready : Readiness::Failed;
    }

    return Readiness::NeedsDisc;
}

cr::assets::InstallError cr::assets::install(const std::string& isoPath, const InstallReport& report) {
    cr::platform::IPlatform* platform = cr::core::service_locator::GetPlatform();
    if (!platform) {
        LOG_ERROR("Asset setup requires a platform.");
        return InstallError::Read;
    }

    auto source = cr::boot::assets::CreateAssetSource(*platform);
    return installFrom(isoPath, report, *source);
}

bool cr::assets::installWithDialogs(const std::string& disc_location) {
    cr::platform::IPlatform* platform = cr::core::service_locator::GetPlatform();
    if (!platform) {
        LOG_ERROR("Asset setup requires a platform.");
        return false;
    }

    auto source = cr::boot::assets::CreateAssetSource(*platform);

    std::string isoPath = disc_location;
    if (isoPath.empty() && !source->AcquireDiscImage(isoPath)) {
        return false;
    }

    const bool installed = installFrom(isoPath, {}, *source) == InstallError::None;
    source->HideConversionProgress();

#if defined(__ANDROID__)
    if (isoPath.rfind("fd:", 0) == 0) {
        int fd = atoi(isoPath.c_str() + 3);
        if (fd >= 0) close(fd);
    }
#endif

    if (!installed) {
        platform->ShowSimpleMessageBox(
            cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
            "Extraction Failed",
            setupFailure.empty() ? "Failed to extract the game disc image." : setupFailure.c_str(),
            nullptr);
        return false;
    }

    Config::WriteConfig();
    return true;
}
