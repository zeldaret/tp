#include "cr/ui/bridge/module.hpp"

#include "cr/net/http.hpp"
#include "cr/platform/common/crash_handler.hpp"
#include "cr/report/facts.hpp"
#include "cr/report/report.hpp"
#include "cr/report/screen.hpp"
#include "cr/ui/open_folder.hpp"
#include "cr/ui/session.hpp"

namespace cr::ui::bridge {
    namespace {
        namespace crash_handler = platform::common::crash_handler;

        const char *phaseName(report::Phase phase) {
            switch (phase) {
                case report::Phase::Sending:
                    return "sending";
                case report::Phase::Sent:
                    return "sent";
                case report::Phase::Failed:
                    return "failed";
                default:
                    return "idle";
            }
        }

        Json textOrNull(const std::string &text) {
            return text.empty() ? Json(nullptr) : Json(text);
        }

        Json crashModJson(const std::optional<report::CrashMod> &crashMod) {
            if (!crashMod)
                return nullptr;
            return {
                {"id", crashMod->id},
                {"name", crashMod->name},
                {"starting", crashMod->starting},
                {"canTurnOff", crashMod->canTurnOff},
            };
        }

        Json crashJson(const std::optional<report::Crash> &crash) {
            if (!crash)
                return nullptr;
            return {
                {"id", crash->id},
                {"summary", crash->summary},
                {"exception", crash->exception},
                {"place", crash->place},
                {"time", crash->time},
                {"version", crash->version},
                {"system", crash->system},
                {"memory", crash->memory},
                {"graphics", crash->graphics},
                {"details", crash->details},
                {"logSize", crash->logSize},
                {"dumpSize", crash->dumpSize},
                {"mod", crashModJson(crash->mod)},
            };
        }

        Json stateJson(const report::State &state) {
            const std::u8string folder = state.folder.u8string();
            return {
                {"phase", phaseName(state.phase)},
                {"reportId", textOrNull(state.reportId)},
                {"error", textOrNull(state.error)},
                {"folder", std::string(folder.begin(), folder.end())},
                {"progress", state.progress},
                {"crash", crashJson(state.crash)},
            };
        }

        Json factsJson() {
            return {
                {"available", net::canUpload()},
                {"version", APP_VERSION},
                {"system", crash_handler::system()},
                {"memory", crash_handler::memory()},
                {"graphics", crash_handler::graphics()},
                {"place", crash_handler::place()},
                {"mods", report::facts::mods().size()},
                {"screenshot", report::screen::png().empty() ? Json(nullptr) : Json(report::screen::kImageName)},
            };
        }

        class Report final : public Module {
        public:
            Report() {
                answer("report/state", &Report::state);
                answer("report/facts", &Report::facts);
                on("report/send", &Report::send);
                on("report/retry", &Report::retry);
                on("report/reset", &Report::reset);
                on("report/restart", &Report::restart);
                on("report/turnOffMod", &Report::turnOffMod);
                on("report/close", &Report::close);
                on("report/openFolder", &Report::openReportFolder);
            }

            void tick(float) override {
                const report::State state = report::state();
                const int screenRevision = report::screen::revision();
                if (state.revision == seenRevision_ && screenRevision == seenScreenRevision_)
                    return;

                seenRevision_ = state.revision;
                seenScreenRevision_ = screenRevision;
                emit({{"type", "report/changed"}, {"state", stateJson(state)}, {"facts", factsJson()}});
            }

        private:
            static Json state(const Json &) {
                return stateJson(report::state());
            }

            static Json facts(const Json &) {
                return factsJson();
            }

            static void send(const Json &message) {
                if (message.value("kind", "") == "crash")
                    report::sendCrash({
                        .description = message.value("description", ""),
                        .contact = message.value("contact", ""),
                        .includeLog = message.value("includeLog", true),
                        .includeDump = message.value("includeDump", false),
                    });
                else
                    report::sendBug({
                        .category = message.value("category", ""),
                        .title = message.value("title", ""),
                        .description = message.value("description", ""),
                        .contact = message.value("contact", ""),
                        .includeScreenshot = message.value("includeScreenshot", true),
                        .includeLog = message.value("includeLog", true),
                    });
            }

            static void retry(const Json &) {
                report::retry();
            }

            static void reset(const Json &) {
                report::reset();
            }

            static void restart(const Json &) {
                if (phase() == Phase::Crash)
                    report::leaveCrash(true);
            }

            static void turnOffMod(const Json &) {
                if (phase() == Phase::Crash)
                    report::turnOffModAndRestart();
            }

            static void close(const Json &) {
                if (phase() == Phase::Crash)
                    report::leaveCrash(false);
            }

            static void openReportFolder(const Json &) {
                const std::filesystem::path folder = report::state().folder;
                if (!folder.empty())
                    openFolder(folder);
            }

            int seenRevision_ = -1;
            int seenScreenRevision_ = -1;
        };

        CR_BRIDGE_MODULE(Report)
    }
}
