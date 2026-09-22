#pragma once

#include "cr/platform/impl/platform_desktop.hpp"

#include <cstddef>
#include <cstdio>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace cr::platform::impl {
    class PlatformWindows : public PlatformDesktop {
    public:
        virtual ~PlatformWindows() = default;

        void Shutdown() override;
        std::string GetName() const override;

        size_t GetMemoryFootprint() const override;

    protected:
        void InstallEmergencyExit() override;
        void InstallCrashHandler() override;

    private:
        static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep);
        static const char* ExceptionCodeToString(DWORD code);
        static void WriteGameState(FILE* log);
        static void WriteSystemInfo(FILE* log);
    };
}
