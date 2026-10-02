#include "cr/platform/impl/platform_android.hpp"

#include <string>
#include <thread>

#include <android/log.h>
#include <unistd.h>

#include <SDL3/SDL.h>

namespace cr::platform::impl {

    bool PlatformAndroid::Initialize() {
        RedirectStdioToLogcat();
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES, "0x0000/0x0000");
        return PlatformDesktop::Initialize();
    }

    std::string PlatformAndroid::GetName() const {
        return "Android (SDL)";
    }

    const char* PlatformAndroid::GetDefaultGpuDriver() const {
        return nullptr;
    }

    bool PlatformAndroid::SupportsProcessRelaunch() const {
        return false;
    }

    bool PlatformAndroid::SupportsOpenGLBackend() const {
        return false;
    }

    float PlatformAndroid::MinRenderScale() const {
        return 0.25f;
    }

    float PlatformAndroid::MaxRenderScale() const {
        return 1.0f;
    }

    void PlatformAndroid::InstallCrashHandler() {}

    void PlatformAndroid::OnInitialized() {
        SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    }

    void PlatformAndroid::RedirectStdioToLogcat() {
        int pipeFds[2];
        if (pipe(pipeFds) != 0) {
            return;
        }
        dup2(pipeFds[1], STDOUT_FILENO);
        dup2(pipeFds[1], STDERR_FILENO);

        std::thread([readFd = pipeFds[0]]() {
            char buf[1024];
            ssize_t n;
            while ((n = read(readFd, buf, sizeof(buf) - 1)) > 0) {
                buf[n] = '\0';
                __android_log_write(ANDROID_LOG_INFO, "CourageReborn", buf);
            }
        }).detach();
    }
}
