#include "cr/platform/impl/platform_ios.hpp"

#include <string>

#include <execinfo.h>
#include <os/log.h>

namespace cr::platform::impl {

    std::string PlatformIOS::GetName() const {
        return "iOS (SDL)";
    }

    const char* PlatformIOS::GetDefaultGpuDriver() const {
        return nullptr;
    }

    bool PlatformIOS::SupportsProcessRelaunch() const {
        return false;
    }

    bool PlatformIOS::SupportsOpenGLBackend() const {
        return false;
    }

    float PlatformIOS::MinRenderScale() const {
        return 0.25f;
    }

    float PlatformIOS::MaxRenderScale() const {
        return 8.0f;
    }

    void PlatformIOS::OnInitialized() {}

    bool PlatformIOS::ShouldShowCrashMessageBox() const {
        return false;
    }

    void PlatformIOS::MirrorCrashToSystemLog(int sig, siginfo_t* info) {
        os_log_error(OS_LOG_DEFAULT,
                     "CourageReborn crash: signal %d (%s) fault=%p",
                     sig, SignalToString(sig),
                     info ? info->si_addr : nullptr);

        void* frames[64];
        int nframes = backtrace(frames, 64);
        for (int i = 0; i < nframes; i++)
            os_log_error(OS_LOG_DEFAULT, "  [%02d] %p", i, frames[i]);
    }
}
