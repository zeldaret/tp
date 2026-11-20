#include "cr/ui/creact_backend.hpp"

#include "rainfall/render/backend.h"
#include "rainfall/render/rf/renderer.h"

#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif

#include <algorithm>
#include <cmath>

namespace cr::ui {
    namespace {
        RFBackendKind activeBackendKind() {
            return g_rfBackend ? g_rfBackend->kind : RF_BACKEND_KIND_NONE;
        }

        const char *backendKindName(RFBackendKind kind) {
            switch (kind) {
                case RF_BACKEND_KIND_SDL3GPU:
                    return "sdl3gpu";
                case RF_BACKEND_KIND_OPENGL:
                    return "opengl";
                case RF_BACKEND_KIND_DEKO3D:
                    return "deko3d";
                case RF_BACKEND_KIND_NONE:
                    return "none";
            }
            return "unknown";
        }

        bool creactBackendFor(RFBackendKind kind, creact_render_backend &out) {
            switch (kind) {
                case RF_BACKEND_KIND_SDL3GPU:
                    out = CREACT_RENDER_BACKEND_SDL3GPU;
                    return true;
                case RF_BACKEND_KIND_OPENGL:
                    out = CREACT_RENDER_BACKEND_OPENGL;
                    return true;
                case RF_BACKEND_KIND_DEKO3D:
                    out = CREACT_RENDER_BACKEND_DEKO3D;
                    return true;
                case RF_BACKEND_KIND_NONE:
                    return false;
            }
            return false;
        }

        bool backendNeedsGpuDevice(RFBackendKind kind) {
            return kind == RF_BACKEND_KIND_SDL3GPU || kind == RF_BACKEND_KIND_DEKO3D;
        }

        std::string unsupportedBackendError(RFBackendKind kind) {
            const char *reported = rfRendererGetBackend();
            return std::string("rainfall backend '") + backendKindName(kind) + "' (driver '" +
                   (reported ? reported : "") + "') has no creact equivalent";
        }
    } // namespace

    SurfaceMetrics readSurfaceMetrics(float /*uiScale*/) {
        int logicalW = 0, logicalH = 0, pixelW = 0, pixelH = 0;
        RFWindow &window = rfRendererGetWindow();
        window.getSize(&logicalW, &logicalH);
        window.getSizeInPixels(&pixelW, &pixelH);

        if (logicalW <= 0 || logicalH <= 0) {
            logicalW = rfRendererGetWindowWidth();
            logicalH = rfRendererGetWindowHeight();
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
        return metrics;
    }

#ifdef __SWITCH__
    float readDisplayRefreshRate() {
        return 60.0f;
    }
#else
    float readDisplayRefreshRate() {
        SDL_Window *window = static_cast<SDL_Window *>(rfRendererGetWindow().getNativeHandle());
        const SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : 0;
        const SDL_DisplayMode *mode = display ? SDL_GetCurrentDisplayMode(display) : nullptr;
        return mode && mode->refresh_rate > 0.0f ? mode->refresh_rate : 0.0f;
    }
#endif

    bool describeRainfallBackend(creact::Host::CreateInfo &info, std::string &error) {
        const RFBackendKind kind = activeBackendKind();

        if (!creactBackendFor(kind, info.backend)) {
            error = unsupportedBackendError(kind);
            return false;
        }

        info.nativeWindow = rfRendererGetWindow().getNativeHandle();

        if (!backendNeedsGpuDevice(kind))
            return true;

        info.nativeDevice = rfRendererGetDevice();
        if (!info.nativeDevice) {
            error =
                    std::string("rainfall backend '") + backendKindName(kind) + "' exposed no GPU device";
            return false;
        }

        if (kind == RF_BACKEND_KIND_DEKO3D) {
            info.nativeQueue = rfRendererGetQueue();
            if (!info.nativeQueue) {
                error = "rainfall backend 'deko3d' exposed no GPU queue";
                return false;
            }
        }
        return true;
    }
} // namespace cr::ui
