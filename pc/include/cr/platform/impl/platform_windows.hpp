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

        RFRendererConfig CreateRainfallConfig(std::string& cacheDir, std::string& backend) override;

        uint64_t GetTickNS() override;
        void DelayNS(uint64_t ns) override;
        uint64_t GetTicks() override;
        void Delay(uint32_t ms) override;
        void PumpEvents() override;
        bool InitVideo() override;
        void ShowOpenFileDialog(FileDialogCallback callback, void* userdata, void* window, const FileDialogFilter* filters, int nfilters, const char* default_location, bool allow_many) override;
        void ShowOpenFolderDialog(FileDialogCallback callback, void* userdata, void* window, const char* default_location, bool allow_many) override;
        bool ShowSimpleMessageBox(MessageBoxFlags flags, const char* title, const char* message, void* window) override;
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