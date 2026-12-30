#include "cr/report/report.hpp"

#include "cr/core/paths.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/platform/common/crash_handler.hpp"
#include "cr/report/crash_trace.hpp"
#include "cr/report/facts.hpp"
#include "cr/report/screen.hpp"
#include "cr/report/upload.hpp"
#include "cr/utility/log.hpp"
#include "cr/utility/log_ring.hpp"
CR_FILENAME_LOGGER();

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <functional>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace cr::report {
    namespace {
        namespace fs = std::filesystem;
        namespace crash_handler = platform::common::crash_handler;
        using Json = nlohmann::json;

        constexpr const char *bugFolderName = "bug_reports";
        constexpr const char *screenshotFile = "screenshot.png";
        constexpr std::uintmax_t maxDumpBytes = 90u * 1024 * 1024;

        std::mutex stateMutex;
        State current;
        std::function<void()> sendJob;
        std::thread worker;
        std::atomic<bool> stopping{false};
        bool leftCrash = false;
        bool wantsRestart = false;

        void update(const std::function<void(State &)> &change) {
            std::lock_guard lock(stateMutex);
            change(current);
            ++current.revision;
        }

        void fail(const std::string &error) {
            LOG_WARN("report: {}", error);
            update([&](State &state) {
                state.phase = Phase::Failed;
                state.error = error;
            });
        }

        std::string formatTime(std::int64_t timestamp, const char *format) {
            const auto seconds = static_cast<std::time_t>(timestamp);
            std::tm local{};
#ifdef _WIN32
            localtime_s(&local, &seconds);
#else
            localtime_r(&seconds, &local);
#endif
            char text[64];
            std::strftime(text, sizeof(text), format, &local);
            return text;
        }

        Json readJson(const fs::path &path) {
            std::ifstream file(path, std::ios::binary);
            return file ? Json::parse(file, nullptr, false) : Json();
        }

        bool writeText(const fs::path &path, const std::string &text) {
            std::ofstream file(path, std::ios::binary | std::ios::trunc);
            file << text;
            file.close();
            return file.good();
        }

        bool writeJson(const fs::path &path, const Json &json) {
            return writeText(path, json.dump(2, ' ', false, Json::error_handler_t::replace));
        }

        std::uintmax_t sizeOf(const fs::path &path) {
            std::error_code ec;
            const std::uintmax_t size = fs::file_size(path, ec);
            return ec ? 0 : size;
        }

        std::uintmax_t sendableDumpSize(const fs::path &folder) {
            const std::uintmax_t size = sizeOf(folder / crash_handler::kDumpFile);
            return size > maxDumpBytes ? 0 : size;
        }

        bool isPending(const fs::path &folder) {
            std::error_code ec;
            return folder.filename().string().starts_with(crash_handler::kFolderPrefix) && fs::exists(folder / crash_handler::kReportFile, ec) &&
                   !fs::exists(folder / crash_handler::kHandledFile, ec);
        }

        std::vector<fs::path> pendingCrashes() {
            std::vector<std::pair<fs::file_time_type, fs::path>> found;
            std::error_code ec;
            for (const auto &entry: fs::directory_iterator(crash_handler::crashFolder(), ec)) {
                if (entry.is_directory(ec) && isPending(entry.path()))
                    found.emplace_back(fs::last_write_time(entry.path() / crash_handler::kReportFile, ec), entry.path());
            }
            std::sort(found.begin(), found.end());

            std::vector<fs::path> folders;
            for (auto &[time, folder]: found)
                folders.push_back(std::move(folder));
            return folders;
        }

        void markHandled(const fs::path &folder) {
            if (!writeText(folder / crash_handler::kHandledFile, ""))
                LOG_WARN("report: could not mark {} as handled", folder.filename().string());
        }

        std::string modName(const Json &report, const std::string &id) {
            for (const Json &listed: report.value("mods", Json::array())) {
                if (listed.value("id", "") == id)
                    return listed.value("name", id);
            }
            return id;
        }

        std::optional<CrashMod> readCrashMod(const Json &report) {
            const std::string id = report.value("runningModId", "");
            if (id.empty())
                return std::nullopt;
            const bool starting = report.value("runningModStarting", false);
            return CrashMod{.id = id, .name = modName(report, id), .starting = starting, .canTurnOff = !starting};
        }

        bool loadCrash(const fs::path &folder) {
            Json report = readJson(folder / crash_handler::kReportFile);
            if (!report.is_object())
                return false;

            crash_trace::nameFrames(folder);
            report["time"] = formatTime(report.value("timestamp", std::int64_t{0}), "%Y-%m-%dT%H:%M:%S");
            report["settings"] = facts::settings();
            const std::optional<CrashMod> crashMod = readCrashMod(report);
            if (crashMod)
                report["runningModName"] = crashMod->name;
            writeJson(folder / crash_handler::kReportFile, report);

            Crash crash;
            crash.id = report.value("id", "");
            crash.summary = report.value("summary", "");
            crash.exception = report.value("exception", "");
            crash.place = report.value("place", "");
            crash.time = report.value("time", "");
            crash.version = report.value("version", "");
            crash.system = report.value("system", "");
            crash.memory = report.value("memory", "");
            crash.graphics = report.value("graphics", "");
            crash.details = crash_trace::details(folder);
            crash.logSize = sizeOf(folder / crash_handler::kLogFile);
            crash.dumpSize = sendableDumpSize(folder);
            crash.mod = crashMod;

            leftCrash = false;
            wantsRestart = false;
            update([&](State &state) {
                const int revision = state.revision;
                state = State();
                state.revision = revision;
                state.folder = folder;
                state.crash = std::move(crash);
            });
            return true;
        }

        void launch(std::function<void()> job) {
            if (state().phase == Phase::Sending || stopping)
                return;
            if (worker.joinable())
                worker.join();
            update([](State &state) {
                state.phase = Phase::Sending;
                state.progress = 0.0f;
                state.error.clear();
                state.reportId.clear();
            });
            sendJob = std::move(job);
            worker = std::thread(sendJob);
        }

        bool reportProgress(std::uint64_t sent, std::uint64_t total) {
            update([&](State &state) { state.progress = total > 0 ? static_cast<float>(static_cast<double>(sent) / static_cast<double>(total)) : 0.0f; });
            return !stopping;
        }

        void uploadParts(const std::vector<Part> &parts) {
            const UploadResult result = upload(parts, reportProgress);
            if (!result.error.empty())
                return fail(result.error);

            LOG_INFO("report: sent as {}", result.reportId);
            update([&](State &state) {
                state.phase = Phase::Sent;
                state.progress = 1.0f;
                state.reportId = result.reportId;
            });
        }

        void addFile(std::vector<Part> &parts, const char *name, const char *contentType, const fs::path &file) {
            if (sizeOf(file) > 0)
                parts.push_back({name, contentType, file});
        }

        void saveCrash(const fs::path &folder, const CrashAnswer &answer) {
            const fs::path reportPath = folder / crash_handler::kReportFile;
            Json report = readJson(reportPath);
            if (!report.is_object())
                return fail("The crash report could not be read.");
            report["description"] = answer.description;
            report["contact"] = answer.contact;
            if (!writeJson(reportPath, report))
                return fail("The report could not be saved.");

            std::vector<Part> parts = {{"report", "application/json", reportPath}};
            addFile(parts, "trace", "text/plain; charset=utf-8", folder / crash_handler::kTextFile);
            if (answer.includeLog)
                addFile(parts, "log", "text/plain; charset=utf-8", folder / crash_handler::kLogFile);
            if (answer.includeDump && sendableDumpSize(folder) > 0)
                addFile(parts, "dump", "application/octet-stream", folder / crash_handler::kDumpFile);
            uploadParts(parts);
        }

        Json describeBug(const Bug &bug, std::int64_t timestamp) {
            return {
                {"kind", "bug"},
                {"category", bug.category},
                {"title", bug.title},
                {"description", bug.description},
                {"contact", bug.contact},
                {"version", APP_VERSION},
                {"system", crash_handler::system()},
                {"memory", crash_handler::memory()},
                {"graphics", crash_handler::graphics()},
                {"place", crash_handler::place()},
                {"timestamp", timestamp},
                {"time", formatTime(timestamp, "%Y-%m-%dT%H:%M:%S")},
                {"mods", facts::mods()},
                {"settings", facts::settings()},
            };
        }

        void saveBug(const fs::path &folder, const Json &report, const std::vector<std::uint8_t> &screenshot, const std::string &log) {
            std::error_code ec;
            fs::create_directories(folder, ec);
            const fs::path reportPath = folder / crash_handler::kReportFile;
            const fs::path screenshotPath = folder / screenshotFile;
            const fs::path logPath = folder / crash_handler::kLogFile;
            const bool saved = writeJson(reportPath, report) && writeText(screenshotPath, std::string(screenshot.begin(), screenshot.end())) && writeText(logPath, log);
            if (!saved)
                return fail("The report could not be saved.");

            std::vector<Part> parts = {{"report", "application/json", reportPath}};
            addFile(parts, "screenshot", "image/png", screenshotPath);
            addFile(parts, "log", "text/plain; charset=utf-8", logPath);
            uploadParts(parts);
        }
    }

    State state() {
        std::lock_guard lock(stateMutex);
        return current;
    }

    bool openCrash(const std::string &name) {
        const fs::path folder = crash_handler::crashFolder() / name;
        if (!isPending(folder))
            return false;
        markHandled(folder);
        return loadCrash(folder);
    }

    bool openPendingCrash() {
        const std::vector<fs::path> folders = pendingCrashes();
        for (const fs::path &folder: folders)
            markHandled(folder);
        return !folders.empty() && loadCrash(folders.back());
    }

    void sendCrash(const CrashAnswer &answer) {
        const State opened = state();
        if (opened.crash)
            launch([folder = opened.folder, answer] { saveCrash(folder, answer); });
    }

    void sendBug(const Bug &bug) {
        if (state().phase == Phase::Sending)
            return;

        const auto timestamp = static_cast<std::int64_t>(std::time(nullptr));
        const fs::path folder = Paths::UserDirFolder(bugFolderName) / formatTime(timestamp, "bug_%Y%m%d_%H%M%S");
        update([&](State &state) { state.folder = folder; });
        launch([folder, report = describeBug(bug, timestamp), screenshot = bug.includeScreenshot ? screen::png() : std::vector<std::uint8_t>(),
                log = bug.includeLog ? log_ring::text() : std::string()] { saveBug(folder, report, screenshot, log); });
    }

    void retry() {
        if (state().phase == Phase::Failed)
            launch(sendJob);
    }

    void reset() {
        update([](State &state) {
            if (state.phase == Phase::Sending)
                return;
            state.phase = Phase::Idle;
            state.progress = 0.0f;
            state.error.clear();
            state.reportId.clear();
        });
    }

    void leaveCrash(bool restart) {
        leftCrash = true;
        wantsRestart = restart;
    }

    void turnOffModAndRestart() {
        const State opened = state();
        if (opened.phase == Phase::Sending || !opened.crash || !opened.crash->mod || !opened.crash->mod->canTurnOff)
            return;
        if (mod::disableBeforeStart(opened.crash->mod->id))
            return leaveCrash(true);

        LOG_WARN("report: could not turn off {}", opened.crash->mod->id);
        update([](State &state) { state.crash->mod->canTurnOff = false; });
    }

    bool crashLeft() {
        return leftCrash;
    }

    bool restartWanted() {
        return wantsRestart;
    }

    void closeCrash() {
        shutdown();
        stopping = false;
        sendJob = nullptr;
        update([](State &state) {
            const int revision = state.revision;
            state = State();
            state.revision = revision;
        });
    }

    void shutdown() {
        stopping = true;
        if (worker.joinable())
            worker.join();
    }
}
