#pragma once

#include "cr/platform/iplatform.hpp"

#include <cstddef>
#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformDesktop : public cr::platform::IPlatform {
    public:
        virtual ~PlatformDesktop() = default;

        bool Initialize() override;

        rainfall::RendererConfig CreateRainfallConfig(std::string& cacheDir, std::string& backend) override;

        uint64_t GetTickNS() override;
        void DelayNS(uint64_t ns) override;
        uint64_t GetTicks() override;
        void Delay(uint32_t ms) override;
        void PumpEvents() override;
        bool InitVideo() override;

        const char* GetDefaultGpuDriver() const override;
        bool SupportsProcessRelaunch() const override;
        bool SupportsOpenGLBackend() const override;
        float MinRenderScale() const override;
        float MaxRenderScale() const override;
        size_t GetMemoryFootprint() const override;

        bool ShowSimpleMessageBox(MessageBoxFlags flags, const char* title, const char* message, void* window) override;

    protected:
        void ApplyDefaultGpuDriverHint();

        virtual void InstallEmergencyExit();
        virtual void OnInitialized() {}

        static void WriteSdlGameState(FILE* log);
    };
}
