#include <atomic>
#include <filesystem>
#include <fstream>

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_timer.h>

#include <siphon.h>

#include "esfa/interface/registry.hpp"
#include "gcesfa/gcesfa.hpp"
#include "gcesfa/progress.hpp"
#include "gcesfa/search/search.hpp"
#include "gcesfa/logger.hpp"

#include "cr/cr.hpp"
#include "cr/core/config/config.hpp"
#include "cr/utility/log.hpp"
#include "cr/core/paths.hpp"

#include "cr/utility/region_format.hpp"

CR_FILENAME_LOGGER();

#define UNCHOSEN_DATA_DIR ""

struct FileDialogResult {
    char path[512];
    std::atomic<bool> done{false};
    bool cancelled = false;
};

static void SDLCALL fileDialogCallback(
    void* userdata,
    const char* const* filelist,
    int filter)
{
    auto* result = static_cast<FileDialogResult*>(userdata);

    if (!filelist) {
        result->cancelled = true;
    } else if (!filelist[0]) {
        result->cancelled = true;
    } else {
        SDL_strlcpy(
            result->path,
            filelist[0],
            sizeof(result->path)
        );
    }

    result->done.store(true, std::memory_order_release);
}

static bool showFilePicker(char* outPath, int size) {
    SDL_DialogFileFilter filters[1];
    filters[0].name = "GameCube Disc Image";
    filters[0].pattern = "iso;gcm;ciso;gcz;wia;rvz;wbfs;nfs;tgc";

    FileDialogResult result = {};
    SDL_ShowOpenFileDialog(fileDialogCallback, &result, NULL, filters, 1, NULL, false);

    while (!result.done) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }

    if (result.cancelled || result.path[0] == '\0') return false;
    snprintf(outPath, size, "%s", result.path);
    return true;
}

static bool showFolderPicker(char* outPath, int size) {
    FileDialogResult result = {};

    SDL_ShowOpenFolderDialog(
        fileDialogCallback,
        &result,
        NULL,
        NULL,
        false
    );

    while (!result.done.load(std::memory_order_acquire)) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }

    if (result.cancelled || result.path[0] == '\0') {
        return false;
    }

    snprintf(outPath, size, "%s", result.path);
    return true;
}

static bool validateISO(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char id[6];
    size_t r = fread(id, 1, sizeof(id), f);
    fclose(f);
    if (r < sizeof(id)) return false;
    for (auto &magic : IMAGE_FORMATS) if (memcmp(id, magic.data(), magic.size()) == 0) return true;
    for (auto &discId : RAW_DISC_IDS) if (memcmp(id, discId.data(), discId.size()) == 0) return true;
    return false;
}

static bool dataExists() {
    const std::filesystem::path dataPath =
        Paths::UserDirFolder(Config::paths.game_folder);

    if (!std::filesystem::exists(dataPath)) {
        return false;
    }

    return std::filesystem::directory_iterator(dataPath) !=
           std::filesystem::directory_iterator();
}

bool siphonExtract(const char* path, const std::string& root) {
    LOG_INFO("Extracting GameCube disc image: {}", path);
    SiphonError err = siphon_disc_extract(
        path, root.c_str(), REGIONS, SDL_arraysize(REGIONS),
        [](void*, const char* msg) { LOG_INFO("[siphon] {}", msg); }, nullptr);

    if (err != SIPHON_OK) {
        LOG_INFO("Disc extraction failed with code {}", (int)err);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
            "Extraction Failed",
            "Failed to extract the game disc image.",
            NULL);
        return false;
    }

    LOG_INFO("Asset extraction complete.");
    return true;
}

void gcesfa_log(gcesfa::LogLevel level, std::string_view msg) {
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

esfa::interface::Registry cr::assets::registry = esfa::interface::Registry{};

bool runGCESFA(const std::filesystem::path& dir) {
    gcesfa::setLogger(gcesfa_log);
    
    gcesfa::RegisterDefaultFormats(cr::assets::registry);

    gcesfa::search::SearchConfig searchConfig;
    searchConfig.match = [](const std::filesystem::path& path) -> gcesfa::search::matchResult {
        return {false, ""};
    };

    auto catalog = gcesfa::BuildAssetCatalog(cr::assets::registry, dir, searchConfig);

    try
    {
        gcesfa::SwapAssets(cr::assets::registry, dir, catalog);
        return true;
    }
    catch (const std::exception& e)
    {
        const auto progress = gcesfa::IsSwapped(dir);

        LOG_ERROR("gcesfa swap failed on '{}': {}",
            progress.failedOn.empty() ? "<unknown>" : progress.failedOn.string(),
            e.what());
        return false;
    }
    catch (...)
    {
        const auto progress = gcesfa::IsSwapped(dir);

        LOG_ERROR("gcesfa swap failed on '{}': unknown error (not derived from std::exception)",
            progress.failedOn.empty() ? "<unknown>" : progress.failedOn.string());
        return false;
    }
}

static constexpr int kSwapSchemaVersion = gcesfa::kSwapSchemaVersion;

static std::filesystem::path schemaFile(const std::filesystem::path& dir) {
    return dir / ".gcesfa_schema";
}

static int readSwapSchema(const std::filesystem::path& dir) {
    std::ifstream in(schemaFile(dir));
    int version = 0;
    if (in) {
        in >> version;
    }
    return version;
}

static void writeSwapSchema(const std::filesystem::path& dir) {
    std::ofstream out(schemaFile(dir), std::ios::trunc);
    if (out) {
        out << kSwapSchemaVersion << '\n';
    } else {
        LOG_ERROR("Failed to write swap schema file: {}", schemaFile(dir).string());
    }
}

static bool swapSchemaCurrent(const std::filesystem::path& dir) {
    if (gcesfa::IsSwapped(dir).status == gcesfa::SwapStatus::NotStarted) {
        return true;
    }
    return readSwapSchema(dir) == kSwapSchemaVersion;
}

static std::filesystem::path masterDir() {
    return Paths::UserDirFolder(Config::paths.game_folder.value + "_master");
}

static bool restoreFromMaster(const std::filesystem::path& dir) {
    const auto master = masterDir();
    std::error_code ec;
    if (!std::filesystem::exists(master, ec)) return false;
    if (std::filesystem::directory_iterator(master, ec) == std::filesystem::directory_iterator()) return false;

    LOG_INFO("Restoring game data from pristine copy at {}", master.string());
    std::filesystem::copy(master, dir, std::filesystem::copy_options::recursive, ec);
    if (ec) {
        LOG_ERROR("Failed to restore from pristine copy: {}", ec.message());
        return false;
    }
    return true;
}

static void saveMaster(const std::filesystem::path& dir) {
    const auto master = masterDir();
    std::error_code ec;
    if (std::filesystem::exists(master, ec)) return;

    LOG_INFO("Saving pristine copy of extracted game data to {}", master.string());
    std::filesystem::copy(dir, master, std::filesystem::copy_options::recursive, ec);
    if (ec) LOG_ERROR("Failed to save pristine copy: {}", ec.message());
}

bool ensureGameAssets(const std::string& disc_location) {
    const auto dataDir = Paths::UserDirFolder(Config::paths.game_folder);

    if (dataExists()) {
        if (swapSchemaCurrent(dataDir)) {
            LOG_INFO("Game data found at: {}", dataDir.string());
            if (!runGCESFA(dataDir)) return false;
            writeSwapSchema(dataDir);
            return true;
        }

        LOG_INFO("Game data at {} was converted by an older gcesfa "
                 "(schema {} vs current {}); reconverting from pristine data",
                 dataDir.string(), readSwapSchema(dataDir), kSwapSchemaVersion);

        std::error_code ec;
        std::filesystem::remove_all(dataDir, ec);
        if (ec) {
            LOG_ERROR("Failed to remove stale game data at {}: {}",
                      dataDir.string(), ec.message());
            return false;
        }
    }

    if (restoreFromMaster(dataDir)) {
        if (!runGCESFA(dataDir)) return false;
        writeSwapSchema(dataDir);
        return true;
    }

    std::string isoPath;

    if (disc_location.empty()) {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            LOG_INFO("SDL_Init failed: {}", SDL_GetError());
            return false;
        }

        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
            GAME_TITLE,
            "Game assets not found.\n\n"
            "Please select your Twilight Princess GameCube disc file.",
            NULL);

        char selectedPath[512] = {};

        while (true) {
            if (!showFilePicker(selectedPath, sizeof(selectedPath))) {
                LOG_INFO("User cancelled file selection.");
                return false;
            }

            if (validateISO(selectedPath)) {
                isoPath = selectedPath;
                break;
            }

            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                "Invalid ISO",
                "Not a recognized Twilight Princess disc image.\n"
                "Supported formats: ISO, CISO, GCZ, WIA, RVZ, WBFS, NFS, TGC\n\n"
                "Please select the correct file.",
                NULL);
        }
    } else {
        isoPath = disc_location;

        if (!validateISO(isoPath.c_str())) {
            LOG_INFO("Invalid disc location: {}", isoPath);
            return false;
        }
    }

    const auto extractRoot =
        Paths::UserDirFolder(Config::paths.game_folder);

    if (!siphonExtract(isoPath.c_str(), extractRoot.string()))
        return false;

    saveMaster(extractRoot);

    if (!runGCESFA(extractRoot))
        return false;

    writeSwapSchema(extractRoot);
    return true;
}

bool ensureDataDirectory() {
    if (Config::paths.data_path.value != UNCHOSEN_DATA_DIR) return true;

    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_INFORMATION,
        GAME_TITLE,
        "Data directory not chosen.\n\n"
        "Please select your desired data directory. This is where your extracted game disc, mods, crash dumps, logs, and all data will live!",
        NULL
    );

    char dataPath[512] = {};

    if (!showFolderPicker(dataPath, sizeof(dataPath))) {
        LOG_INFO("User cancelled folder selection.");
        return false;
    }

    Config::paths.data_path.value = dataPath;
    return true;
}

bool cr::assets::setup(const std::string& disc_location) {
    if (!ensureDataDirectory()) return false;
    if (!ensureGameAssets(disc_location)) return false;

    Config::WriteConfig();
    return true;
}
