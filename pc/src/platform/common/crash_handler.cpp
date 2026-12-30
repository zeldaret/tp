#include "cr/platform/common/crash_handler.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/cr.hpp"
#include "cr/mod/running_mod.hpp"
#include "cr/utility/log_ring.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>

namespace cr::platform::common::crash_handler {
    namespace {
        template<std::size_t Size>
        class Snapshot {
        public:
            void set(std::string_view text) {
                const int next = 1 - current_.load();
                const std::size_t length = std::min(text.size(), Size - 1);
                std::memcpy(text_[next], text.data(), length);
                text_[next][length] = '\0';
                current_.store(next);
            }

            const char *get() const {
                return text_[current_.load()];
            }

        private:
            char text_[2][Size] = {};
            std::atomic<int> current_{0};
        };

        Snapshot<128> sSystem;
        Snapshot<64> sMemory;
        Snapshot<256> sGraphics;
        Snapshot<128> sPlace;
        Snapshot<16384> sMods;
        std::atomic<bool> sReporterEnabled{true};

        void writeField(Output &output, std::string_view name, const char *value) {
            output.put("  \"");
            output.put(name);
            output.put("\": \"");
            for (const char *character = value; *character; ++character) {
                const auto code = static_cast<unsigned char>(*character);
                if (code == '"' || code == '\\')
                    output.put("\\");
                if (code < 0x20) {
                    output.put("\\u");
                    output.hex(code, 4);
                } else {
                    output.put(std::string_view(character, 1));
                }
            }
            output.put("\",\n");
        }
    }

    bool sLogLockInit = false;

    std::filesystem::path crashFolder() {
        static const std::filesystem::path dumpDir = Paths::UserDirFolder(Config::paths.crash_dumps);
        Paths::EnsureDirectory(dumpDir);
        return dumpDir;
    }

    std::string GetCrashDumpDirectory() {
        return crashFolder().string();
    }

    std::string GetConfigPath() {
        namespace fs = std::filesystem;
        static const fs::path configPath = []() {
            fs::path launch = fs::path(Paths::GetLaunchDir() + CONFIG_FILENAME);
            std::error_code ec;
            if (fs::exists(launch, ec)) {
                return launch;
            }
            return fs::path(Paths::GetWriteDir() + CONFIG_FILENAME);
        }();
        return configPath.string();
    }

    void WriteLogRing(FILE *log) {
        std::fprintf(log, "\nConsole Output:\n");
        FileOutput output(log);
        log_ring::write(output);
    }

    const char *buildStamp() {
        return __DATE__ " " __TIME__;
    }

    void setSystem(std::string_view system) {
        sSystem.set(system);
    }

    void setMemory(std::string_view memory) {
        sMemory.set(memory);
    }

    void setGraphics(std::string_view graphics) {
        sGraphics.set(graphics);
    }

    void setPlace(std::string_view place) {
        sPlace.set(place);
    }

    void setModsJson(std::string_view mods) {
        sMods.set(mods);
    }

    std::string system() {
        return sSystem.get();
    }

    std::string memory() {
        return sMemory.get();
    }

    std::string graphics() {
        return sGraphics.get();
    }

    std::string place() {
        return sPlace.get();
    }

    void setReporterEnabled(bool enabled) {
        sReporterEnabled = enabled;
    }

    bool reporterEnabled() {
        return sReporterEnabled;
    }

    void writeReport(Output &output, const CrashSummary &crash) {
        const char *mods = sMods.get();
        const mod::running::RunningMod runningMod = mod::running::current();

        output.put("{\n");
        writeField(output, "kind", "crash");
        writeField(output, "id", crash.name);
        writeField(output, "summary", crash.summary);
        writeField(output, "exception", crash.exception);
        writeField(output, "place", sPlace.get());
        writeField(output, "version", APP_VERSION);
        writeField(output, "system", sSystem.get());
        writeField(output, "memory", sMemory.get());
        writeField(output, "graphics", sGraphics.get());
        if (*runningMod.id) {
            writeField(output, "runningModId", runningMod.id);
            output.put("  \"runningModStarting\": ");
            output.put(runningMod.starting ? "true,\n" : "false,\n");
        }
        output.put("  \"timestamp\": ");
        output.number(crash.timestamp);
        output.put(",\n  \"mods\": ");
        output.put(*mods ? mods : "[]");
        output.put("\n}\n");
    }

    void writeRunningMod(Output &output) {
        const mod::running::RunningMod runningMod = mod::running::current();
        if (!*runningMod.id)
            return;
        output.put("Mod:       ");
        output.put(runningMod.id);
        output.put(runningMod.starting ? " (was starting)\n" : " (was running)\n");
    }
}
