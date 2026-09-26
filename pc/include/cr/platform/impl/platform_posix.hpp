#pragma once

#include "cr/platform/impl/platform_desktop.hpp"

#include <csignal>
#include <cstddef>
#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformPosix : public PlatformDesktop {
    public:
        virtual ~PlatformPosix() = default;

        void Shutdown() override;
        std::string GetName() const override;

        size_t GetMemoryFootprint() const override;

    protected:
        void InstallCrashHandler() override;
        void OnInitialized() override;

        virtual void WriteRegisters(FILE* log, void* ctx);
        virtual void WriteBacktrace(FILE* log);
        virtual void WriteMemoryInfo(FILE* log);
        virtual void MirrorCrashToSystemLog(int sig, siginfo_t* info);
        virtual bool ShouldShowCrashMessageBox() const;

        void WriteSystemInfo(FILE* log);

        static const char* SignalToString(int sig);
        static void WriteGameState(FILE* log);
        static void WriteConfig(FILE* log);

        static PlatformPosix* sInstance;

    private:
        static void CrashHandlerPosix(int sig, siginfo_t* info, void* ctx);
    };
}
