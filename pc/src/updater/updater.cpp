#include "cr/updater/updater.hpp"
#include "cr/core/config/config.hpp"
#include "cr/net/http.hpp"
#include "cr/updater/install.hpp"
#include "cr/updater/releases.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <atomic>
#include <functional>
#include <mutex>
#include <thread>

namespace cr::updater {
    namespace {
        std::mutex stateMutex;
        Status state;
        std::thread worker;
        std::atomic<bool> busy{false};
        std::atomic<bool> stopping{false};

        void update(const std::function<void(Status &)> &change) {
            std::lock_guard lock(stateMutex);
            change(state);
            ++state.revision;
        }

        void fail(const std::string &error) {
            LOG_WARN("updater: {}", error);
            update([&](Status &status) {
                status.phase = Phase::Failed;
                status.error = error;
            });
        }

        constexpr const char *releasesUrl = "https://api.github.com/repos/Linifadomra/Courage-Rebirthed/releases?per_page=30";

        void runCheck() {
            update([](Status &status) {
                status.phase = Phase::Checking;
                status.error.clear();
            });

            const net::Response response = net::get(releasesUrl);
            if (!response.error.empty())
                return fail(response.error);
            if (response.status != 200)
                return fail("GitHub answered with status " + std::to_string(response.status));

            const std::vector<Release> releases = parseReleases(response.body);
            const bool newer = !releases.empty() && isNewer(releases.front().version, APP_VERSION);
            update([&](Status &status) {
                status.releases = releases;
                status.latest = newer ? std::optional(releases.front()) : std::nullopt;
                status.phase = newer ? Phase::Available : Phase::UpToDate;
            });
        }

        bool reportProgress(std::uint64_t received, std::uint64_t total) {
            update([&](Status &status) {
                status.received = received;
                status.total = total;
                if (total != 0 && received >= total)
                    status.phase = Phase::Installing;
            });
            return !stopping;
        }

        void runInstall(const Release &release) {
            update([&](Status &status) {
                status.phase = Phase::Downloading;
                status.received = 0;
                status.total = release.size;
                status.error.clear();
            });

            std::string error;
            if (!installRelease(release, reportProgress, error))
                return fail(error);

            update([](Status &status) { status.phase = Phase::Installed; });
        }

        void runStart() {
            const std::optional<Release> updated = finishPreviousUpdate();
            if (updated)
                update([&](Status &status) { status.updated = updated; });
            if (Config::updater.auto_check.value && net::available())
                runCheck();
        }

        void launch(std::function<void()> job) {
            if (stopping || busy.exchange(true))
                return;
            if (worker.joinable())
                worker.join();
            worker = std::thread([job = std::move(job)] {
                job();
                busy = false;
            });
        }
    }

    void start() {
        launch(runStart);
    }

    void shutdown() {
        stopping = true;
        if (worker.joinable())
            worker.join();
    }

    void check() {
        launch(runCheck);
    }

    void install() {
        const std::optional<Release> release = status().latest;
        if (!release || !canInstall())
            return;
        if (release->assetUrl.empty() || release->sha256.empty())
            return fail("this release has no download for your platform");

        launch([release = *release] { runInstall(release); });
    }

    void acknowledgeUpdate() {
        update([](Status &status) { status.updated.reset(); });
    }

    bool canInstall() {
        return installSupported() && net::available();
    }

    bool relaunch() {
        return relaunchGame();
    }

    Status status() {
        std::lock_guard lock(stateMutex);
        return state;
    }

    int revision() {
        std::lock_guard lock(stateMutex);
        return state.revision;
    }
}
