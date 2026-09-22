#include "cr/platform/impl/platform_posix.hpp"

#include "cr/platform/common/crash_handler.hpp"
#include "cr/utility/log.hpp"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <string>
#include <filesystem>

#include <signal.h>
#include <pthread.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>

CR_FILENAME_LOGGER();

alignas(16) static char sAltStack[65536];
static char sCrashDumpDir[512] = "";
static pthread_t sMainThread;

namespace cr::platform::impl {

    PlatformPosix* PlatformPosix::sInstance = nullptr;

    void PlatformPosix::Shutdown() {
        _Exit(0);
    }

    std::string PlatformPosix::GetName() const {
        return "POSIX (SDL)";
    }

    void PlatformPosix::OnInitialized() {
        if (const char* base = SDL_GetBasePath()) {
            chdir(base);
        }
    }

    size_t PlatformPosix::GetMemoryFootprint() const {
#if defined(__linux__)
        FILE* f = fopen("/proc/self/statm", "r");
        if (!f) {
            return 0;
        }
        unsigned long total = 0, resident = 0;
        const int n = fscanf(f, "%lu %lu", &total, &resident);
        fclose(f);
        if (n != 2) {
            return 0;
        }
        return static_cast<size_t>(resident) * static_cast<size_t>(sysconf(_SC_PAGESIZE));
#else
        return 0;
#endif
    }

    void PlatformPosix::InstallCrashHandler() {
        sInstance = this;
        sMainThread = pthread_self();
        std::string dir = cr::platform::common::crash_handler::GetCrashDumpDirectory();
        snprintf(sCrashDumpDir, sizeof(sCrashDumpDir), "%s", dir.c_str());

        cr::platform::common::crash_handler::sLogLockInit = true;

        stack_t ss = {};
        ss.ss_sp    = sAltStack;
        ss.ss_size  = sizeof(sAltStack);
        ss.ss_flags = 0;
        sigaltstack(&ss, NULL);

        struct sigaction sa = {};
        sa.sa_sigaction = CrashHandlerPosix;
        sa.sa_flags     = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
        sigemptyset(&sa.sa_mask);

        sigaction(SIGSEGV, &sa, NULL);
        sigaction(SIGABRT, &sa, NULL);
        sigaction(SIGFPE,  &sa, NULL);
        sigaction(SIGILL,  &sa, NULL);
        sigaction(SIGBUS,  &sa, NULL);
        LOG_INFO("Crash handler armed (dumps -> {})\n", sCrashDumpDir);
    }

    void PlatformPosix::WriteRegisters(FILE* log, void* ctx) {
        (void)log;
        (void)ctx;
    }

    void PlatformPosix::WriteBacktrace(FILE* log) {
        (void)log;
    }

    void PlatformPosix::WriteMemoryInfo(FILE* log) {
        (void)log;
    }

    void PlatformPosix::MirrorCrashToSystemLog(int sig, siginfo_t* info) {
        (void)sig;
        (void)info;
    }

    bool PlatformPosix::ShouldShowCrashMessageBox() const {
        return true;
    }

    // === Private ===
    const char* PlatformPosix::SignalToString(int sig) {
        switch (sig) {
            case SIGSEGV: return "SIGSEGV (Segmentation Fault)";
            case SIGABRT: return "SIGABRT (Abort)";
            case SIGFPE:  return "SIGFPE (Floating Point Exception)";
            case SIGILL:  return "SIGILL (Illegal Instruction)";
            case SIGBUS:  return "SIGBUS (Bus Error)";
            default:      return "UNKNOWN";
        }
    }

    void PlatformPosix::WriteGameState(FILE* log) {
        WriteSdlGameState(log);
    }

    void PlatformPosix::WriteSystemInfo(FILE* log) {
        fprintf(log, "\nSystem:\n");

        struct utsname uts;
        if (uname(&uts) == 0) {
            fprintf(log, "  OS: %s %s %s\n", uts.sysname, uts.release, uts.machine);
        }

        WriteMemoryInfo(log);
    }

    void PlatformPosix::WriteConfig(FILE* log) {
        const std::string path = cr::platform::common::crash_handler::GetConfigPath();
        FILE* cfg = fopen(path.c_str(), "r");
        if (!cfg) {
            fprintf(log, "\nConfig: (no config.ini found)\n");
            return;
        }
        fprintf(log, "\nConfig (config.ini):\n");
        char line[512];
        while (fgets(line, sizeof(line), cfg)) {
            char* nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            fprintf(log, "  %s\n", line);
        }
        fclose(cfg);
    }

    void PlatformPosix::CrashHandlerPosix(int sig, siginfo_t* info, void* ctx) {
        PlatformPosix* self = sInstance;
        char logPath[600];

        if (self) {
            self->MirrorCrashToSystemLog(sig, info);
        }

        time_t now = time(NULL);
        struct tm t;
        localtime_r(&now, &t);

        snprintf(logPath, sizeof(logPath), "%s/crash_%04d%02d%02d_%02d%02d%02d.txt",
                sCrashDumpDir[0] ? sCrashDumpDir : ".",
                t.tm_year+1900, t.tm_mon+1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);

        FILE* log = fopen(logPath, "w");
        if (log) {
            fprintf(log, "=== CRASH REPORT ===\n");
            fprintf(log, "Version: %s\n", APP_VERSION);
            fprintf(log, "Build:   %s %s\n", __DATE__, __TIME__);

            char timeBuf[64];
            ctime_r(&now, timeBuf);
            fprintf(log, "Time:    %s", timeBuf);
            fprintf(log, "==========================================\n");

            fprintf(log, "\nSignal: %d (%s)\n", sig, SignalToString(sig));
            if (info)
                fprintf(log, "Fault Address: %p\n", info->si_addr);

            if (self) {
                self->WriteRegisters(log, ctx);

                fprintf(log, "\nStack Trace:\n");
                self->WriteBacktrace(log);
            }

            WriteGameState(log);
            WriteConfig(log);
            if (self) {
                self->WriteSystemInfo(log);
            }
            cr::platform::common::crash_handler::WriteLogRing(log);

            fprintf(log, "\n=== END CRASH REPORT ===\n");
            fclose(log);
        }

        char msg[1024];
        snprintf(msg, sizeof(msg),
                 "The game has crashed.\n\n"
                 "Signal: %d (%s)\n\n"
                 "Crash log: %s\n\n"
                 "Please share the crash log when reporting.",
                 sig, SignalToString(sig), logPath);

        const bool showBox = self ? self->ShouldShowCrashMessageBox() : true;
        if (showBox && pthread_equal(pthread_self(), sMainThread)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Courage-Reborn - Program crash", msg, NULL);
        } else {
            fprintf(stderr, "%s\n", msg);
        }

        signal(sig, SIG_DFL);
        raise(sig);
    }
}
