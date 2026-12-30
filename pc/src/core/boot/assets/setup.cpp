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

#include <dolphin/dvd.h>
#include <siphon.h>

#ifdef __SWITCH__
extern "C" {
#include <switch/result.h>
#include <switch/runtime/devices/fs_dev.h>
}
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <atomic>
#include <chrono>
#include <system_error>
#include <thread>
#include <vector>

CR_FILENAME_LOGGER();

esfa::interface::Registry cr::assets::registry{};

namespace {

constexpr int kSwapSchemaVersion = gcesfa::kSwapSchemaVersion;
constexpr std::chrono::seconds kBusyRetryTime{5};
constexpr std::chrono::milliseconds kBusyRetryDelay{100};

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

std::filesystem::path previousDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_previous");
}

std::filesystem::path masterDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_master");
}

std::filesystem::path masterPartialDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_master_partial");
}

bool canPassByItself(const std::error_code& ec) {
    return ec == std::errc::permission_denied || ec == std::errc::device_or_resource_busy ||
           ec == std::errc::directory_not_empty;
}

template<typename Action>
std::error_code retryWhileBusy(const Action& action) {
    const auto giveUpAt = std::chrono::steady_clock::now() + kBusyRetryTime;
    std::error_code ec = action();
    while (canPassByItself(ec) && std::chrono::steady_clock::now() < giveUpAt) {
        std::this_thread::sleep_for(kBusyRetryDelay);
        ec = action();
    }
    return ec;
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
    ec = retryWhileBusy([&dir] {
        std::error_code removeEc;
        std::filesystem::remove_all(dir, removeEc);
        return removeEc;
    });
    if (ec) {
        LOG_ERROR("Failed to remove {}: {}", dir.string(), ec.message());
        return false;
    }
#endif
    return true;
}

bool moveFolder(const std::filesystem::path& from, const std::filesystem::path& to) {
    const std::error_code ec = retryWhileBusy([&from, &to] {
        std::error_code renameEc;
        std::filesystem::rename(from, to, renameEc);
        return renameEc;
    });
    if (ec) {
        LOG_ERROR("Failed to move {} to {}: {}", from.string(), to.string(), ec.message());
        return false;
    }
    return true;
}

std::filesystem::path finishedFile(const std::filesystem::path& dir) {
    return dir / ".cr_finished";
}

void markPartialFinished(const std::string& source) {
    std::ofstream out(finishedFile(partialDir()), std::ios::trunc);
    out << source << '\n';
}

bool partialFinished() {
    std::error_code ec;
    return std::filesystem::exists(finishedFile(partialDir()), ec);
}

std::string discImageKey(const std::string& isoPath) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(isoPath, ec);
    return ec ? "" : isoPath + "|" + std::to_string(size);
}

bool partialFinishedFrom(const std::string& source) {
    std::ifstream in(finishedFile(partialDir()));
    std::string finishedSource;
    return !source.empty() && std::getline(in, finishedSource) && finishedSource == source;
}

bool discardPartial() {
    std::error_code ec;
    std::filesystem::remove(finishedFile(partialDir()), ec);
    return removeTree(partialDir());
}

bool replaceWithPartial(const std::filesystem::path& root) {
    const auto previous = previousDir();
    if (dataExists()) {
        if (!removeTree(previous) || !moveFolder(root, previous)) {
            return false;
        }
    } else if (!removeTree(root)) {
        return false;
    }

    std::error_code ec;
    if (!moveFolder(partialDir(), root)) {
        if (std::filesystem::exists(previous, ec)) {
            moveFolder(previous, root);
        }
        return false;
    }

    std::filesystem::remove(finishedFile(root), ec);
    removeTree(previous);
    return true;
}

void recoverInterruptedInstall(const std::filesystem::path& root) {
    removeTree(masterPartialDir());

    const auto previous = previousDir();
    std::error_code ec;
    if (!std::filesystem::exists(previous, ec)) {
        return;
    }
    if (dataExists()) {
        removeTree(previous);
        return;
    }
    LOG_INFO("Putting back the game data from {}", previous.string());
    if (removeTree(root)) {
        moveFolder(previous, root);
    }
}

bool adoptFinishedPartial(const std::filesystem::path& root) {
    if (dataExists() || !partialFinished()) {
        return false;
    }
    LOG_INFO("Using the finished game data from {}", partialDir().string());
    return replaceWithPartial(root);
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

    const std::string source = discImageKey(path);
    if (partialFinishedFrom(source)) {
        LOG_INFO("The disc image is already extracted to {}", partialDir().string());
    } else {
        if (!discardPartial()) {
            return cr::assets::InstallError::Busy;
        }

        cr::assets::InstallReport progress = report;
        const SiphonError err = siphon_disc_extract(
            path, partialDir().string().c_str(), REGIONS, NUM_REGIONS, siphonLog, &progress);

        if (err != SIPHON_OK) {
            LOG_INFO("Disc extraction failed with code {}", (int)err);
            discardPartial();
            return installError(err);
        }
        markPartialFinished(source);
    }

    if (!replaceWithPartial(root)) {
        return cr::assets::InstallError::Busy;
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

bool isTwilightPrincess(const std::filesystem::path& dir) {
    cr::game::DiscIdentity identity{};
    cr::game::Version version{};
    return cr::game::ReadDiscIdentity(dir, identity) && cr::game::IdentifyDisc(identity, version);
}

bool hasGameData(const std::filesystem::path& dir) {
    std::error_code ec;
    return std::filesystem::is_directory(dir / "files", ec) &&
           std::filesystem::is_regular_file(dir / "sys" / "main.dol", ec) &&
           isTwilightPrincess(dir);
}

std::filesystem::path resolvedPath(const std::filesystem::path& path) {
    std::error_code ec;
    const auto resolved = std::filesystem::weakly_canonical(path, ec);
    return ec ? std::filesystem::absolute(path).lexically_normal() : resolved;
}

bool isInside(const std::filesystem::path& inner, const std::filesystem::path& outer) {
    const auto innerPath = resolvedPath(inner);
    const auto outerPath = resolvedPath(outer);
    return std::mismatch(outerPath.begin(), outerPath.end(), innerPath.begin(), innerPath.end()).first == outerPath.end();
}

bool overlaps(const std::filesystem::path& first, const std::filesystem::path& second) {
    return isInside(first, second) || isInside(second, first);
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
                 "reextracting from {}.", dir.string(), isoPath);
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

bool isSameDisc(const std::filesystem::path& first, const std::filesystem::path& second) {
    cr::game::DiscIdentity firstDisc{};
    cr::game::DiscIdentity secondDisc{};
    return cr::game::ReadDiscIdentity(first, firstDisc) && cr::game::ReadDiscIdentity(second, secondDisc) &&
           std::strcmp(firstDisc.gameCode, secondDisc.gameCode) == 0 &&
           std::strcmp(firstDisc.makerCode, secondDisc.makerCode) == 0 &&
           firstDisc.discRevision == secondDisc.discRevision;
}

void discardOutdatedMaster(const std::filesystem::path& dir) {
    std::error_code ec;
    if (std::filesystem::exists(masterDir(), ec) && !isSameDisc(masterDir(), dir)) {
        removeTree(masterDir());
    }
}

bool restoreFromMaster(const std::filesystem::path& dir) {
    const auto master = masterDir();
    std::error_code ec;
    if (!std::filesystem::exists(master, ec)) return false;
    if (!hasGameData(master)) {
        LOG_ERROR("The pristine copy at {} is not complete", master.string());
        return false;
    }

    LOG_INFO("Restoring game data from pristine copy at {}", master.string());
    if (!discardPartial()) return false;

    std::filesystem::copy(master, partialDir(), std::filesystem::copy_options::recursive, ec);
    if (ec) {
        LOG_ERROR("Failed to restore from pristine copy: {}", ec.message());
        discardPartial();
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
    if (gcesfa::IsSwapped(dir).status != gcesfa::SwapStatus::NotStarted) return;

    LOG_INFO("Saving pristine copy of extracted game data to {}", master.string());
    const auto partial = masterPartialDir();
    if (!removeTree(partial)) return;

    std::filesystem::copy(dir, partial, std::filesystem::copy_options::recursive, ec);
    if (ec) {
        LOG_ERROR("Failed to save pristine copy: {}", ec.message());
        removeTree(partial);
        return;
    }
    moveFolder(partial, master);
#endif
}

std::string setupFailure;

std::string conversionFailedMessage(const std::filesystem::path& dir) {
    return "Converting the game assets in\n" + dir.string() + "\nfailed. See the log for details.";
}

std::string folderBusyMessage(const std::filesystem::path& dir) {
    return "Another program is using the folder\n" + dir.string() + "\nClose it and try again.";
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

bool isUsableFolder(const std::filesystem::path& folder, bool unswapped) {
    if (!hasGameData(folder)) {
        return false;
    }
    if (unswapped) {
        return gcesfa::IsSwapped(folder).status == gcesfa::SwapStatus::NotStarted;
    }
    return swapSchemaCurrent(folder);
}

cr::assets::InstallError copyExtracted(const std::filesystem::path& folder, const std::filesystem::path& root) {
    using cr::assets::InstallError;

    if (overlaps(folder, root) || overlaps(folder, partialDir()) || overlaps(folder, previousDir())) {
        setupFailure = "The folder overlaps the game's own data folder:\n" + folder.string();
        return InstallError::NotGameFolder;
    }

    if (!discardPartial()) {
        setupFailure = folderBusyMessage(partialDir());
        return InstallError::Busy;
    }

    std::error_code ec;
    std::filesystem::copy(folder, partialDir(), std::filesystem::copy_options::recursive, ec);
    if (ec) {
        LOG_ERROR("Failed to copy extracted assets from '{}': {}", folder.string(), ec.message());
        setupFailure = "Failed to copy extracted assets from:\n" + folder.string();
        discardPartial();
        return InstallError::Read;
    }
    markPartialFinished(folder.string());

    if (!replaceWithPartial(root)) {
        setupFailure = folderBusyMessage(root);
        return InstallError::Busy;
    }
    return InstallError::None;
}

cr::assets::InstallError mountGameDisc(const std::string& isoPath) {
    using cr::assets::InstallError;

    if (!cr::assets::dvd::mountDiscImage(isoPath)) {
        setupFailure = "Failed to mount disc image:\n" + isoPath;
        return InstallError::Read;
    }
    if (!isTwilightPrincess({})) {
        cr::assets::dvd::unmount();
        setupFailure = "'" + isoPath + "' is not a supported Twilight Princess disc.";
        return InstallError::WrongDisc;
    }
    return InstallError::None;
}

bool isWiiDisc(const std::string& location, bool isDir) {
    constexpr char kWiiIdPrefix[] = "RZD";
    constexpr size_t kWiiIdPrefixLength = sizeof(kWiiIdPrefix) - 1;

    if (isDir) {
        cr::game::DiscIdentity identity{};
        return cr::game::ReadDiscIdentity(location, identity) &&
               std::strncmp(identity.gameCode, kWiiIdPrefix, kWiiIdPrefixLength) == 0;
    }

    SiphonDiscInfo info{};
    const SiphonError err = siphon_disc_inspect(
        location.c_str(), &info,
        [](void*, const char* msg) { LOG_INFO("[siphon] {}", msg); }, nullptr);
    return err == SIPHON_OK && std::strncmp(info.game_id, kWiiIdPrefix, kWiiIdPrefixLength) == 0;
}

cr::assets::InstallError installFrom(const std::string& isoPath, const cr::assets::InstallReport& report,
                                     cr::boot::assets::IAssetSource& source) {
    using cr::assets::InstallError;
    using cr::assets::InstallStage;

    registerFormats();

    const int mode = Config::paths.asset_source_mode.value;
    std::error_code dirEc;
    const bool isDir = std::filesystem::is_directory(isoPath, dirEc) && !dirEc;

    const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);
    cr::assets::dvd::unmount();

    if (isWiiDisc(isoPath, isDir)) {
        LOG_ERROR("Wii discs are not supported: {}", isoPath);
        setupFailure = "Wii discs are not supported yet. Pick a GameCube disc.";
        return InstallError::WiiDisc;
    }

    if (isDir) {
        const bool unswapped = mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED;
        if (!isUsableFolder(isoPath, unswapped)) {
            LOG_ERROR("'{}' has no usable Twilight Princess game data", isoPath);
            setupFailure = "This folder has no usable Twilight Princess game data:\n" + isoPath;
            return InstallError::NotGameFolder;
        }

        if (unswapped) {
            Config::paths.disc_path.value = isoPath;
            cr::assets::dvd::mountExtractedUnswapped(isoPath);
            return InstallError::None;
        }

        std::error_code eqEc;
        const bool alreadyInPlace = std::filesystem::equivalent(isoPath, extractRoot, eqEc);
        if (!alreadyInPlace) {
            const InstallError copied = copyExtracted(isoPath, extractRoot);
            if (copied != InstallError::None) {
                return copied;
            }
        }
        discardOutdatedMaster(extractRoot);
        if (alreadyInPlace) {
            saveMaster(extractRoot);
        }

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
        const InstallError mounted = mountGameDisc(isoPath);
        if (mounted == InstallError::None) {
            Config::paths.disc_path.value = isoPath;
        }
        return mounted;
    }

    const InstallError extracted = siphonExtract(isoPath.c_str(), extractRoot, report);
    if (extracted != InstallError::None) {
        setupFailure = extracted == InstallError::Busy ? folderBusyMessage(extractRoot)
                                                       : "Extracting the disc image failed:\n" + isoPath;
        return extracted;
    }
    discardOutdatedMaster(extractRoot);

    if (mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED) {
        cr::assets::dvd::mountExtractedUnswapped();
        return InstallError::None;
    }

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

namespace {
constexpr u32 kSoundArchiveSignature = 0x41415F3C;
constexpr u32 kArchiveSignature = 0x52415243;

struct BootFile {
    std::string path;
    u32 signature;
};

std::vector<std::string> messageFolders() {
    if (cr::game::IsRegionJpn()) {
        return {"Msgjp"};
    }
    if (cr::game::IsRegionPal()) {
        return {"Msguk", "Msgde", "Msgfr", "Msgsp", "Msgit"};
    }
    return {"Msgus"};
}

bool isUsable(const BootFile& file) {
    DVDFileInfo info{};
    if (!DVDOpen(file.path.c_str(), &info)) {
        return false;
    }

    u32 signature = 0;
    const s32 bytesRead = DVDReadPrio(&info, &signature, sizeof(signature), 0, 2);
    DVDClose(&info);
    return bytesRead == static_cast<s32>(sizeof(signature)) && signature == file.signature;
}
}

std::string cr::assets::findUnusableBootFile() {
    std::vector<BootFile> bootFiles = {
        {"/Audiores/Z2Sound.baa", kSoundArchiveSignature},
        {"/Audiores/Seqs/Z2SoundSeqs.arc", kArchiveSignature},
    };
    for (const std::string& folder : messageFolders()) {
        bootFiles.push_back({"/res/" + folder + "/bmgres.arc", kArchiveSignature});
    }

    for (const BootFile& file : bootFiles) {
        if (!isUsable(file)) {
            return file.path;
        }
    }
    return {};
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

    const auto extractRoot = Paths::UserDirFolder(Config::paths.game_folder);
    recoverInterruptedInstall(extractRoot);

    const int mode = Config::paths.asset_source_mode.value;

    if (mode == AssetSourceMode::ASSET_SOURCE_DISC_IMAGE) {
        const std::string isoPath = !disc_location.empty() ? disc_location : Config::paths.disc_path.value;
        if (isoPath.empty() || !cr::boot::assets::IsValidDiscImage(isoPath.c_str())) {
            return Readiness::NeedsDisc;
        }
        const InstallError mounted = mountGameDisc(isoPath);
        if (mounted == InstallError::WrongDisc) {
            return Readiness::NeedsDisc;
        }
        if (mounted != InstallError::None) {
            return Readiness::Failed;
        }
        if (Config::paths.disc_path.value != isoPath) {
            Config::paths.disc_path.value = isoPath;
            Config::WriteConfig();
        }
        return Readiness::Ready;
    }

    const bool adopted = adoptFinishedPartial(extractRoot);

    if (dataExists() && !disc_location.empty() &&
        !installedDiscMatches(extractRoot, disc_location)) {
        return Readiness::NeedsDisc;
    }

    if (mode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_UNSWAPPED) {
        const std::string configuredPath = !disc_location.empty() ? disc_location : Config::paths.disc_path.value;
        std::error_code ec;
        if (!configuredPath.empty() && std::filesystem::is_directory(configuredPath, ec) &&
            isTwilightPrincess(configuredPath)) {
            cr::assets::dvd::mountExtractedUnswapped(configuredPath);
            return Readiness::Ready;
        }
        if (dataExists() && isTwilightPrincess(extractRoot)) {
            cr::assets::dvd::mountExtractedUnswapped();
            return Readiness::Ready;
        }
        return Readiness::NeedsDisc;
    }

    cr::assets::dvd::unmount();

    if (dataExists() && isTwilightPrincess(extractRoot)) {
        if (swapSchemaCurrent(extractRoot)) {
            if (adopted) {
                discardOutdatedMaster(extractRoot);
                saveMaster(extractRoot);
            }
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
