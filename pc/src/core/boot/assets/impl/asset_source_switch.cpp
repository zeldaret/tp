#include "cr/boot/assets/impl/asset_source_switch.hpp"

#include "cr/boot/assets/setup.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/utility/log.hpp"

extern "C" {
#include <switch/runtime/devices/console.h>
#include <sys/iosupport.h>
}

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <string>

CR_FILENAME_LOGGER();

namespace {

constexpr std::array<const char*, 7> kDiscExtensions = {
    ".iso", ".gcm", ".ciso", ".gcz", ".wia", ".rvz", ".wbfs"
};

bool hasDiscExtension(const std::filesystem::path& file) {
    std::string extension = file.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

    return std::find(kDiscExtensions.begin(), kDiscExtensions.end(), extension) != kDiscExtensions.end();
}

std::string findDiscImage(const std::filesystem::path& folder) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        if (!entry.is_regular_file(error) || !hasDiscExtension(entry.path())) {
            continue;
        }

        const std::string candidate = entry.path().string();
        if (cr::boot::assets::IsValidDiscImage(candidate.c_str())) {
            return candidate;
        }
    }
    return "";
}

const devoptab_t* sGameOutput = nullptr;
const devoptab_t* sConsoleOutput = nullptr;

void openConsole() {
    sGameOutput = devoptab_list[STD_OUT];
    if (sConsoleOutput != nullptr) {
        devoptab_list[STD_OUT] = sConsoleOutput;
    }
    consoleInit(nullptr);
    sConsoleOutput = devoptab_list[STD_OUT];
}

void closeConsole() {
    fflush(stdout);
    consoleExit(nullptr);
    devoptab_list[STD_OUT] = sGameOutput;
}

void showExtractionNotice(const std::string& discPath) {
    printf("\n  %s\n\n", GAME_TITLE);
    printf("  Extracting %s\n\n", discPath.c_str());
    printf("  This takes several minutes. Please wait.\n");
    consoleUpdate(nullptr);
}

}

namespace cr::boot::assets::impl {

    AssetSourceSwitch::AssetSourceSwitch(cr::platform::IPlatform& platform)
        : mPlatform(platform) {}

    bool AssetSourceSwitch::EnsureDataDirectory() {
        Config::paths.data_path.value = Paths::GetWriteDir();
        Paths::EnsureDirectory(Paths::GetUserDir());
        Config::WriteConfig();
        return true;
    }

    bool AssetSourceSwitch::AcquireDiscImage(std::string& outPath) {
        const std::string discPath = findDiscImage(Paths::GetUserDir());
        if (discPath.empty()) {
            const std::string message =
                "Copy your Twilight Princess disc image (ISO, GCM, CISO, GCZ, WIA, RVZ or WBFS) to\n" +
                Paths::GetUserDir().string() + "\nand start the game again.";

            mPlatform.ShowSimpleMessageBox(
                cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
                "Game assets not found.",
                message.c_str(),
                nullptr);
            return false;
        }

        LOG_INFO("Selected disc image: {}", discPath);
        if (!mConsoleReady) {
            openConsole();
            mConsoleReady = true;
        }
        showExtractionNotice(discPath);
        outPath = discPath;
        return true;
    }

    void AssetSourceSwitch::ShowConversionProgress(std::size_t processed, std::size_t total) {
        if (!mConsoleReady) {
            openConsole();
            mConsoleReady = true;
        }

        printf("\x1b[2J\x1b[1;1H");
        printf("\n  %s\n\n", GAME_TITLE);
        if (total == 0) {
            printf("  Scanning game assets...\n");
        } else {
            const unsigned percent = static_cast<unsigned>(processed * 100 / total);
            printf("  Converting game assets\n\n");
            printf("  %zu / %zu  (%u%%)\n\n", processed, total, percent);
            printf("  This only happens once. Please wait.\n");
        }
        consoleUpdate(nullptr);
    }

    void AssetSourceSwitch::HideConversionProgress() {
        if (mConsoleReady) {
            closeConsole();
            mConsoleReady = false;
        }
    }
}
