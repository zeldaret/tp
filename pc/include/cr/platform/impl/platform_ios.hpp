#pragma once

#include "cr/platform/impl/platform_apple.hpp"

#include <csignal>
#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformIOS : public PlatformApple {
    public:
        virtual ~PlatformIOS() = default;

        std::string GetName() const override;

        const char* GetDefaultGpuDriver() const override;
        bool SupportsProcessRelaunch() const override;
        bool SupportsOpenGLBackend() const override;
        float MinRenderScale() const override;
        float MaxRenderScale() const override;

    protected:
        void OnInitialized() override;

        void MirrorCrashToSystemLog(int sig, siginfo_t* info) override;
        bool ShouldShowCrashMessageBox() const override;
    };
}
