#include "cr/ui/bridge/module.hpp"

#include "cr/ui/session.hpp"
#include "cr/updater/updater.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif

namespace cr::ui::bridge {
    namespace {
        const char *phaseName(updater::Phase phase) {
            switch (phase) {
                case updater::Phase::Idle:
                    return "idle";
                case updater::Phase::Checking:
                    return "checking";
                case updater::Phase::UpToDate:
                    return "upToDate";
                case updater::Phase::Available:
                    return "available";
                case updater::Phase::Downloading:
                    return "downloading";
                case updater::Phase::Installing:
                    return "installing";
                case updater::Phase::Installed:
                    return "installed";
                case updater::Phase::Failed:
                    return "failed";
            }
            return "idle";
        }

        Json releaseJson(const updater::Release &release) {
            return {
                {"version", release.version},
                {"name", release.name},
                {"notes", release.notes},
                {"published", release.published},
                {"pageUrl", release.pageUrl},
                {"size", release.size},
            };
        }

        Json optionalReleaseJson(const std::optional<updater::Release> &release) {
            return release ? releaseJson(*release) : Json(nullptr);
        }

        Json stateJson() {
            const updater::Status status = updater::status();
            Json releases = Json::array();
            for (const updater::Release &release: status.releases)
                releases.push_back(releaseJson(release));

            return {
                {"phase", phaseName(status.phase)},
                {"current", APP_VERSION},
                {"canInstall", updater::canInstall()},
                {"latest", optionalReleaseJson(status.latest)},
                {"updated", optionalReleaseJson(status.updated)},
                {"releases", std::move(releases)},
                {"error", status.error},
                {"received", status.received},
                {"total", status.total},
            };
        }

        class Updater final : public Module {
        public:
            Updater() {
                answer("updater/state", &Updater::state);
                on("updater/check", &Updater::check);
                on("updater/install", &Updater::install);
                on("updater/restart", &Updater::restart);
                on("updater/acknowledge", &Updater::acknowledge);
                on("updater/open", &Updater::open);
            }

            void tick(float) override {
                const int revision = updater::revision();
                if (revision == seenRevision_)
                    return;

                seenRevision_ = revision;
                emit({{"type", "updater/changed"}, {"state", stateJson()}});
            }

        private:
            int seenRevision_ = -1;

            static Json state(const Json &) {
                return stateJson();
            }

            static void check(const Json &) {
                updater::check();
            }

            static void install(const Json &) {
                updater::install();
            }

            static void restart(const Json &) {
                if (updater::status().phase != updater::Phase::Installed)
                    return;
                if (!updater::relaunch())
                    LOG_WARN("could not relaunch after the update, the player has to start the game again");
                requestExit();
            }

            static void acknowledge(const Json &) {
                updater::acknowledgeUpdate();
            }

            static void open(const Json &message) {
                const std::string url = message.value("url", "");
                if (!url.starts_with("https://github.com/"))
                    return;
#ifdef __SWITCH__
                LOG_WARN("cannot open {} on Switch", url);
#else
                if (!SDL_OpenURL(url.c_str()))
                    LOG_WARN("failed to open {}: {}", url, SDL_GetError());
#endif
            }
        };

        CR_BRIDGE_MODULE(Updater)
    }
}
