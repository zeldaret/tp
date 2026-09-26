#pragma once

#include "cr/platform/impl/platform_posix.hpp"

#include <string>

namespace cr::platform::impl {
    class PlatformAndroid : public PlatformPosix {
    public:
        virtual ~PlatformAndroid() = default;

        bool Initialize() override;

        std::string GetName() const override;

        const char* GetDefaultGpuDriver() const override;
        bool SupportsProcessRelaunch() const override;
        bool SupportsOpenGLBackend() const override;
        float MinRenderScale() const override;
        float MaxRenderScale() const override;

    protected:
        void InstallCrashHandler() override;
        void OnInitialized() override;

    private:
        static void RedirectStdioToLogcat();
    };
}
