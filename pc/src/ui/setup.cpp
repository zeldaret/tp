#include "cr/ui/setup.hpp"

#include "cr/core/config/config.hpp"
#include "cr/platform/common/sdl.hpp"

#include <future>
#include <mutex>

namespace cr::ui::setup {
    namespace {
        constexpr cr::platform::common::dialogs::FileFilter kDiscFilter{"GameCube Disc Image", "iso;gcm;ciso;gcz;wia;rvz;wbfs"};

        std::mutex sMutex;
        State sState;
        bool sBrowsing = false;

        bool canPick(Step step) {
            return step == Step::Pick || step == Step::ChooseMode || step == Step::Error;
        }

        void update(Step step, int done, int total) {
            std::lock_guard lock(sMutex);
            sState.step = step;
            sState.done = done;
            sState.total = total;
            sState.revision++;
        }

        void onPicked(void *userdata, const char *const *files, int) {
            std::lock_guard lock(sMutex);
            sBrowsing = false;
            if (!files || !files[0] || !canPick(sState.step))
                return;

            sState.path = files[0];
            sState.isFolder = (userdata != nullptr);
            sState.step = Step::ChooseMode;
            sState.error = assets::InstallError::None;
            sState.revision++;
        }

        bool tryBeginBrowse() {
            std::lock_guard lock(sMutex);
            if (sBrowsing || !canPick(sState.step))
                return false;
            sBrowsing = true;
            return true;
        }

        void onReport(assets::InstallStage stage, int done, int total) {
            update(stage == assets::InstallStage::Extracting ? Step::Extracting : Step::Converting, done, total);
        }

        void runInstall(const std::string &path) {
            const assets::InstallError error = assets::install(path, onReport);

            std::lock_guard lock(sMutex);
            sState.step = error == assets::InstallError::None ? Step::Done : Step::Error;
            sState.error = error;
            sState.revision++;
        }

        std::future<void> sInstaller;
    } // namespace

    void begin() {
        std::lock_guard lock(sMutex);
        sState.step = Step::Pick;
        sState.revision++;
    }

    bool finished() {
        std::lock_guard lock(sMutex);
        return sState.step == Step::Finished;
    }

    State state() {
        std::lock_guard lock(sMutex);
        return sState;
    }

#ifdef __SWITCH__
    void browse() {
    }

    void browseFolder() {
    }
#else
    void browse() {
        if (!tryBeginBrowse())
            return;

        cr::platform::common::dialogs::ShowOpenFileDialog(onPicked, nullptr, nullptr, &kDiscFilter, 1, nullptr, false);
    }

    void browseFolder() {
        if (!tryBeginBrowse())
            return;

        cr::platform::common::dialogs::ShowOpenFolderDialog(onPicked, reinterpret_cast<void *>(1), nullptr, nullptr, false);
    }
#endif

    void back() {
        std::lock_guard lock(sMutex);
        if (sState.step != Step::ChooseMode && sState.step != Step::Error)
            return;
        sState.step = Step::Pick;
        sState.error = assets::InstallError::None;
        sState.revision++;
    }

    void extract(const std::string &path, int mode) {
        {
            std::lock_guard lock(sMutex);
            if (path.empty() || !canPick(sState.step))
                return;

            const int resolvedMode = mode >= 0 ? mode : Config::paths.asset_source_mode.value;
            Config::paths.asset_source_mode.value = resolvedMode;
            sState.step = (resolvedMode == AssetSourceMode::ASSET_SOURCE_EXTRACTED_SWAPPED && sState.isFolder)
                              ? Step::Converting
                              : Step::Extracting;
            sState.path = path;
            sState.done = 0;
            sState.total = 0;
            sState.error = assets::InstallError::None;
            sState.revision++;
        }

        sInstaller = std::async(std::launch::async, runInstall, path);
    }

    void finish() {
        {
            std::lock_guard lock(sMutex);
            if (sState.step != Step::Done)
                return;
            sState.step = Step::Finished;
            sState.revision++;
        }

        Config::WriteConfig();
    }
} // namespace cr::ui::setup
