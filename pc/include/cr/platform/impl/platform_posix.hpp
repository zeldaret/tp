#pragma once

#include "cr/platform/iplatform.hpp"

#include <csignal>
#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformPosix : public cr::platform::IPlatform {
    public:
        virtual ~PlatformPosix() = default;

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
        static void CrashHandlerPosix(int sig, siginfo_t* info, void* ctx);
        static const char* SignalToString(int sig);
        static void WriteRegisters(FILE* log, void* ctx);
        static void WriteGameState(FILE* log);
        static void WriteSystemInfo(FILE* log);
        static void WriteConfig(FILE* log);
    };
}
