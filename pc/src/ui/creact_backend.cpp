#include "cr/ui/creact_backend.hpp"

#include "rainfall/render/backend.h"
#include "rainfall/render/rf/renderer.h"

#ifdef __SWITCH__
#include <creact_nx/creact_nx.h>
#include <deko3d.h>
#else
#include <SDL3/SDL.h>
#endif

#include <algorithm>
#include <cmath>

namespace cr::ui {
    namespace {
        rainfall::backend::Kind activeBackendKind() {
            return g_rfBackend ? g_rfBackend->kind : rainfall::backend::Kind::None;
        }

        const char *backendKindName(rainfall::backend::Kind kind) {
            switch (kind) {
                case rainfall::backend::Kind::Sdl3gpu:
                    return "sdl3gpu";
                case rainfall::backend::Kind::Opengl:
                    return "opengl";
                case rainfall::backend::Kind::Deko3d:
                    return "deko3d";
                case rainfall::backend::Kind::None:
                    return "none";
            }
            return "unknown";
        }

        bool creactBackendFor(rainfall::backend::Kind kind, creact_render_backend &out) {
            switch (kind) {
                case rainfall::backend::Kind::Sdl3gpu:
                    out = CREACT_RENDER_BACKEND_SDL3GPU;
                    return true;
                case rainfall::backend::Kind::Opengl:
                    out = CREACT_RENDER_BACKEND_OPENGL;
                    return true;
                case rainfall::backend::Kind::Deko3d:
                    out = CREACT_RENDER_BACKEND_EXTERNAL;
                    return true;
                case rainfall::backend::Kind::None:
                    return false;
            }
            return false;
        }

        bool backendNeedsGpuDevice(rainfall::backend::Kind kind) {
            return kind == rainfall::backend::Kind::Sdl3gpu || kind == rainfall::backend::Kind::Deko3d;
        }

#ifdef __SWITCH__
        Insets windowSafeArea(int, int, float) {
            return {};
        }
#else
        Insets windowSafeArea(int logicalW, int logicalH, float density) {
            SDL_Window *window = static_cast<SDL_Window *>(rainfall::renderer::getWindow().getNativeHandle());
            SDL_Rect safe{};
            if (!window || !SDL_GetWindowSafeArea(window, &safe) || safe.w <= 0 || safe.h <= 0)
                return {};
            return {
                    .top = static_cast<float>(safe.y) * density,
                    .right = static_cast<float>(logicalW - safe.x - safe.w) * density,
                    .bottom = static_cast<float>(logicalH - safe.y - safe.h) * density,
                    .left = static_cast<float>(safe.x) * density,
            };
        }
#endif

        std::string unsupportedBackendError(rainfall::backend::Kind kind) {
            const char *reported = rainfall::renderer::getBackend();
            return std::string("rainfall backend '") + backendKindName(kind) + "' (driver '" +
                   (reported ? reported : "") + "') has no creact equivalent";
        }
    } // namespace

    SurfaceMetrics readSurfaceMetrics(float /*uiScale*/) {
        int logicalW = 0, logicalH = 0, pixelW = 0, pixelH = 0;
        rainfall::Window &window = rainfall::renderer::getWindow();
        window.getSize(&logicalW, &logicalH);
        window.getSizeInPixels(&pixelW, &pixelH);

        if (logicalW <= 0 || logicalH <= 0) {
            logicalW = rainfall::renderer::getWindowWidth();
            logicalH = rainfall::renderer::getWindowHeight();
            pixelW = logicalW;
            pixelH = logicalH;
        }

        const float windowDensity = (logicalW > 0 && pixelW > 0)
                                        ? static_cast<float>(pixelW) / static_cast<float>(logicalW)
                                        : 1.0f;

        SurfaceMetrics metrics;
        metrics.logicalWidth = logicalW;
        metrics.logicalHeight = logicalH;
        metrics.scale = windowDensity;
        metrics.windowDensity = windowDensity;
        metrics.safeArea = windowSafeArea(logicalW, logicalH, windowDensity);
        return metrics;
    }

#ifdef __SWITCH__
    float readDisplayRefreshRate() {
        return 60.0f;
    }
#else
    float readDisplayRefreshRate() {
        SDL_Window *window = static_cast<SDL_Window *>(rainfall::renderer::getWindow().getNativeHandle());
        const SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : 0;
        const SDL_DisplayMode *mode = display ? SDL_GetCurrentDisplayMode(display) : nullptr;
        return mode && mode->refresh_rate > 0.0f ? mode->refresh_rate : 0.0f;
    }
#endif

#ifdef __SWITCH__
    float readDisplayContentScale() {
        return 1.0f;
    }
#else
    float readDisplayContentScale() {
        SDL_Window *window = static_cast<SDL_Window *>(rainfall::renderer::getWindow().getNativeHandle());
        const SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : 0;
        const float scale = display ? SDL_GetDisplayContentScale(display) : 0.0f;
        return scale > 0.0f ? scale : 1.0f;
    }
#endif

    bool describeRainfallBackend(creact::Host::CreateInfo &info, std::string &error) {
        const rainfall::backend::Kind kind = activeBackendKind();

        if (!creactBackendFor(kind, info.backend)) {
            error = unsupportedBackendError(kind);
            return false;
        }

        info.nativeWindow = rainfall::renderer::getWindow().getNativeHandle();

        if (!backendNeedsGpuDevice(kind))
            return true;

        info.nativeDevice = rainfall::renderer::getDevice();
        if (!info.nativeDevice) {
            error =
                    std::string("rainfall backend '") + backendKindName(kind) + "' exposed no GPU device";
            return false;
        }

#ifdef __SWITCH__
        if (kind == rainfall::backend::Kind::Deko3d) {
            creact_nx_register();
            info.nativeQueue = rainfall::renderer::getQueue();
            if (!info.nativeQueue) {
                error = "rainfall backend 'deko3d' exposed no GPU queue";
                return false;
            }
            info.nativeDeviceFlags = DkDeviceFlags_DepthMinusOneToOne | DkDeviceFlags_OriginLowerLeft;
        }
#endif
        return true;
    }
} // namespace cr::ui
