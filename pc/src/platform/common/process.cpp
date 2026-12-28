#include "cr/platform/common/process.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstdint>

#if defined(_WIN32)
#include "cr/core/platform/windows.hpp"
#elif (defined(__linux__) && !defined(__ANDROID__)) || (defined(__APPLE__) && !PLATFORM_IOS)
#define CR_CAN_SPAWN 1
#include <csignal>
#include <spawn.h>
#include <unistd.h>
#ifdef __APPLE__
#include <crt_externs.h>
#include <mach-o/dyld.h>
#else
extern char **environ;
#endif
#endif

namespace cr::platform::common::process {
#if defined(_WIN32)
    namespace {
        wchar_t sExecutable[1024];
        wchar_t sCommand[1400];

        bool start(const wchar_t *arguments) {
            rememberExecutable();
            if (!sExecutable[0])
                return false;

            _snwprintf_s(sCommand, _countof(sCommand), _TRUNCATE, L"\"%s\"%s", sExecutable, arguments);
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            PROCESS_INFORMATION process{};
            const bool started =
                CreateProcessW(nullptr, sCommand, nullptr, nullptr, FALSE, DETACHED_PROCESS | CREATE_BREAKAWAY_FROM_JOB, nullptr, nullptr, &startup, &process) ||
                CreateProcessW(nullptr, sCommand, nullptr, nullptr, FALSE, DETACHED_PROCESS, nullptr, nullptr, &startup, &process);
            if (!started)
                return false;

            AllowSetForegroundWindow(process.dwProcessId);
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            return true;
        }
    }

    void rememberExecutable() {
        if (sExecutable[0])
            return;
        const DWORD length = GetModuleFileNameW(nullptr, sExecutable, _countof(sExecutable));
        if (length >= _countof(sExecutable))
            sExecutable[0] = L'\0';
    }

    bool startGame() {
        return start(L"");
    }

    bool startCrashReporter(const char *reportName) {
        wchar_t arguments[256];
        _snwprintf_s(arguments, _countof(arguments), _TRUNCATE, L" %hs %hs", kCrashReportOption, reportName);
        return start(arguments);
    }
#elif defined(CR_CAN_SPAWN)
    namespace {
        char sExecutable[4096];

        char **environment() {
#ifdef __APPLE__
            return *_NSGetEnviron();
#else
            return environ;
#endif
        }

        bool start(char *const *arguments) {
            if (!sExecutable[0])
                return false;

            sigset_t unblocked;
            sigemptyset(&unblocked);
            posix_spawnattr_t attributes;
            if (posix_spawnattr_init(&attributes) != 0)
                return false;
            posix_spawnattr_setsigmask(&attributes, &unblocked);
            posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK);

            pid_t child = 0;
            const int result = posix_spawn(&child, sExecutable, nullptr, &attributes, arguments, environment());
            posix_spawnattr_destroy(&attributes);
            return result == 0;
        }
    }

    void rememberExecutable() {
        if (sExecutable[0])
            return;
#ifdef __APPLE__
        std::uint32_t size = sizeof(sExecutable);
        if (_NSGetExecutablePath(sExecutable, &size) != 0)
            sExecutable[0] = '\0';
#else
        if (const char *appImage = std::getenv("APPIMAGE")) {
            std::snprintf(sExecutable, sizeof(sExecutable), "%s", appImage);
            return;
        }
        const ssize_t length = readlink("/proc/self/exe", sExecutable, sizeof(sExecutable) - 1);
        sExecutable[length > 0 ? length : 0] = '\0';
#endif
    }

    bool startGame() {
        rememberExecutable();
        char *arguments[] = {sExecutable, nullptr};
        return start(arguments);
    }

    bool startCrashReporter(const char *reportName) {
        char *arguments[] = {sExecutable, const_cast<char *>(kCrashReportOption), const_cast<char *>(reportName), nullptr};
        return start(arguments);
    }
#else
    void rememberExecutable() {}

    bool startGame() {
        return false;
    }

    bool startCrashReporter(const char *) {
        return false;
    }
#endif
}
