#pragma once

#include <algorithm>
#include <string>
#include <cstdint>
#include <cstddef>
#include "cr/utility/castable.hpp"
#include "rainfall/render/rf/renderer.h"

namespace cr::platform {
    class IPlatform : public cr::utility::Castable {
    public:
        enum class MessageBoxFlags : uint32_t {
            MSG_ERROR = 0x00000010u,
            MSG_WARNING = 0x00000020u,
            MSG_INFORMATION = 0x00000040u,
            MSG_BUTTONS_LEFT_TO_RIGHT = 0x00000080u,
            MSG_BUTTONS_RIGHT_TO_LEFT = 0x00000100u
        };

        virtual ~IPlatform() = default;

        virtual bool Initialize() = 0;
        virtual void Shutdown() = 0;

        virtual std::string GetName() const = 0;

        virtual rainfall::RendererConfig CreateRainfallConfig(std::string& cacheDir, std::string& backend) = 0;

        virtual uint64_t GetTickNS() = 0;
        virtual void DelayNS(uint64_t ns) = 0;
        virtual uint64_t GetTicks() = 0;
        virtual void Delay(uint32_t ms) = 0;
        virtual void PumpEvents() = 0;

        virtual bool InitVideo() = 0;
        virtual void OnWindowCreated() {}

        virtual const char* GetDefaultGpuDriver() const = 0;
        virtual bool SupportsProcessRelaunch() const = 0;
        virtual bool SupportsOpenGLBackend() const = 0;
        virtual float MinRenderScale() const = 0;
        virtual float MaxRenderScale() const = 0;
        float ClampRenderScale(float scale) const {
            return std::clamp(scale, MinRenderScale(), MaxRenderScale());
        }
        virtual size_t GetMemoryFootprint() const = 0;

        virtual bool ShowSimpleMessageBox(MessageBoxFlags flags, const char* title, const char* message, void* window) = 0;

    protected:
        virtual void InstallCrashHandler() = 0;
    };
}