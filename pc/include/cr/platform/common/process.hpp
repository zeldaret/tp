#pragma once

namespace cr::platform::common::process {
    inline constexpr const char *kCrashReportOption = "--crash-report";

    void rememberExecutable();

    bool startGame();

    bool startCrashReporter(const char *reportName);
}
