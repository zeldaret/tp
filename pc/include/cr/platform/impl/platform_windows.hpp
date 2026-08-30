#pragma once

#include "cr/platform/iplatform.hpp"

#include <cstdio>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace cr::platform::impl {
    class PlatformWindows : public cr::platform::IPlatform {
    public:
        virtual ~PlatformWindows() = default;

        bool Initialize() override;
        void Shutdown() override;

        std::string GetName() const override;

        uint64_t GetTickNS() override;
        void DelayNS(uint64_t ns) override;
    protected:
        void InstallEmergencyExit();
        void InstallCrashHandler();
    private:
        static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep);
        static const char* ExceptionCodeToString(DWORD code);
        static void WriteGameState(FILE* log);
        static void WriteSystemInfo(FILE* log);
    };
}