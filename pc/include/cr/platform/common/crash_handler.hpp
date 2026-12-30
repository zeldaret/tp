#pragma once

#include "cr/platform/common/output.hpp"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

namespace cr::platform::common::crash_handler {
    inline constexpr const char *kFolderPrefix = "crash_";
    inline constexpr const char *kTextFile = "crash.txt";
    inline constexpr const char *kLogFile = "log.txt";
    inline constexpr const char *kDumpFile = "crash.dmp";
    inline constexpr const char *kModulesFile = "modules.txt";
    inline constexpr const char *kReportFile = "report.json";
    inline constexpr const char *kHandledFile = "handled";

    extern bool sLogLockInit;

    struct CrashSummary {
        const char *name = "";
        const char *summary = "";
        const char *exception = "";
        std::int64_t timestamp = 0;
    };

    std::filesystem::path crashFolder();

    std::string GetCrashDumpDirectory();

    std::string GetConfigPath();

    void WriteLogRing(FILE *log);

    const char *buildStamp();

    void setSystem(std::string_view system);

    void setMemory(std::string_view memory);

    void setGraphics(std::string_view graphics);

    void setPlace(std::string_view place);

    void setModsJson(std::string_view mods);

    std::string system();

    std::string memory();

    std::string graphics();

    std::string place();

    void setReporterEnabled(bool enabled);

    bool reporterEnabled();

    void writeReport(Output &output, const CrashSummary &crash);

    void writeRunningMod(Output &output);
}
