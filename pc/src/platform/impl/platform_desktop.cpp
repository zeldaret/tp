#include "cr/platform/impl/platform_desktop.hpp"

#include "cr/platform/common/emergency_exit.hpp"
#include "cr/platform/common/sdl.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/utility/log.hpp"

#include <csignal>
#include <cstring>

#include <SDL3/SDL.h>

CR_FILENAME_LOGGER();

namespace cr::platform::impl {
    bool PlatformDesktop::Initialize() {
        InstallCrashHandler();
        InstallEmergencyExit();
        cr::platform::common::sdl::InitializeSDLMeta();
        OnInitialized();
        return true;
    }

    rainfall::RendererConfig PlatformDesktop::CreateRainfallConfig(std::string& cacheDir, std::string& backend) {
        rainfall::RendererConfig config;
        memset(&config, 0, sizeof(config));
        config.shaderCacheDir = cacheDir.c_str();
        config.gameWidth      = 608;
        config.gameHeight     = 448;
        config.windowWidth    = Config::display.width;
        config.windowHeight   = Config::display.height;
        config.renderScale    = ClampRenderScale(static_cast<float>(Config::display.render_scale));
        config.windowMode     = static_cast<rainfall::WindowMode>(static_cast<int>(Config::display.window_mode));
        config.windowTitle    = APP_NAME;

        config.getClearColor  = [](float* r, float* g, float* b, float* a) {
            *r = 0.0f;
            *g = 0.0f;
            *b = 0.0f;
            *a = 1.0f;
        };

        config.onEvent = cr::input::ProcessEvent;

        config.backendChoice = rainfall::backend::Choice::Auto;
        if (backend == "opengl") {
            if (!SupportsOpenGLBackend()) {
                LOG_INFO("[GPU] OpenGL backend is unavailable on {}, falling back to auto", GetName());
            } else {
                config.backendChoice = rainfall::backend::Choice::Opengl;
            }
        } else if (backend == "sdl3gpu") {
            config.backendChoice = rainfall::backend::Choice::Sdl3gpu;
            ApplyDefaultGpuDriverHint();
            SDL_SetHint(SDL_HINT_HIDAPI_IGNORE_DEVICES, "0x1e71/0x0000");
        } else if (backend == "auto") {
            config.backendChoice = rainfall::backend::Choice::Auto;
            ApplyDefaultGpuDriverHint();
        } else {
            LOG_INFO("[GPU] Unknown backend: {}", backend);
        }
        return config;
    }

    void PlatformDesktop::ApplyDefaultGpuDriverHint() {
        const char* current = SDL_GetHint(SDL_HINT_GPU_DRIVER);
        if (current && current[0] != 0) {
            LOG_INFO("[GPU] Using driver override: {}", current);
            return;
        }

        const char* driver = GetDefaultGpuDriver();
        if (!driver) {
            return;
        }

        SDL_SetHint(SDL_HINT_GPU_DRIVER, driver);
        LOG_INFO("[GPU] Requesting driver: {}", driver);
    }

    const char* PlatformDesktop::GetDefaultGpuDriver() const {
        return nullptr;
    }

    bool PlatformDesktop::SupportsProcessRelaunch() const {
        return true;
    }

    bool PlatformDesktop::SupportsOpenGLBackend() const {
        return true;
    }

    float PlatformDesktop::MinRenderScale() const {
        return 1.0f;
    }

    float PlatformDesktop::MaxRenderScale() const {
        return 8.0f;
    }

    size_t PlatformDesktop::GetMemoryFootprint() const {
        return 0;
    }

    void PlatformDesktop::InstallEmergencyExit() {
        std::signal(SIGINT, cr::platform::common::emergency_exit::HandleEmergencyExit);
#ifdef SIGTERM
        std::signal(SIGTERM, cr::platform::common::emergency_exit::HandleEmergencyExit);
#endif
    }

    void PlatformDesktop::WriteSdlGameState(FILE* log) {
        fprintf(log, "\nGame State:\n");
        const char* gpuDriver = SDL_GetHint(SDL_HINT_GPU_DRIVER);
        if (gpuDriver) {
            fprintf(log, "  GPU Driver: %s\n", gpuDriver);
        }

        fprintf(log, "  SDL Version: %d.%d.%d\n",
                SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    }

    uint64_t PlatformDesktop::GetTickNS() {
        return static_cast<uint64_t>(SDL_GetTicksNS());
    }

    void PlatformDesktop::DelayNS(uint64_t ns) {
        SDL_DelayNS(static_cast<Uint64>(ns));
    }

    uint64_t PlatformDesktop::GetTicks() {
        return static_cast<uint64_t>(SDL_GetTicks());
    }

    void PlatformDesktop::Delay(uint32_t ms) {
        SDL_Delay(ms);
    }

    void PlatformDesktop::PumpEvents() {
        SDL_PumpEvents();
    }

    bool PlatformDesktop::InitVideo() {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
            LOG_INFO("SDL_Init failed: {}", SDL_GetError());
            return false;
        }
        return true;
    }

    bool PlatformDesktop::ShowSimpleMessageBox(MessageBoxFlags flags, const char* title, const char* message, void* window) {
        return SDL_ShowSimpleMessageBox(
            static_cast<Uint32>(flags),
            title,
            message,
            static_cast<SDL_Window*>(window)
        );
    }
}
