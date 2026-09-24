#ifndef CR_UI_OVERLAY_HPP
#define CR_UI_OVERLAY_HPP

#include "cr/ui/creact_backend.hpp"

#include "rainfall/render/rf/renderer.h"

#include <creact/creact.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace cr::ui {

/// @brief SDLK_ESCAPE, spelled without pulling SDL into this header.
inline constexpr std::uint32_t kDefaultToggleKey = 0x0000001bu;

/**
 * @brief The creact UI drawn over the game.
 *
 * Rainfall owns the window, the GPU device and the frame; this only paints
 * into the frame Rainfall is already presenting. Install the hooks before
 * rfRendererInit(), then open() once the renderer is up.
 */
class Overlay {
public:
    struct Config {
        std::filesystem::path assetsRoot;
        std::filesystem::path bundleCachePath;
        /// Key that toggles the overlay. Zero disables the built-in toggle.
        std::uint32_t toggleKey = kDefaultToggleKey;
        /// Used only while Rainfall reports no usable window size.
        int fallbackWidth = 640;
        int fallbackHeight = 480;
    };

    Overlay() = default;
    ~Overlay();

    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;

    void installHooks(RFRendererConfig& config);

    bool open(const Config& config);
    void close();

    void tick(float dt);

    bool visible() const { return visible_; }
    void setVisible(bool visible);
    void toggle() { setVisible(!visible_); }

    bool needsRedraw() const;
    float nextDeadlineSeconds() const;
    float frameIntervalSeconds() const { return frameInterval_; }

    bool opened() const { return host_ != nullptr; }
    const char* error() const { return error_.c_str(); }
    SurfaceMetrics metrics() const { return metrics_; }

private:
    void presentGL(int framebufferWidth, int framebufferHeight);
    void presentInto(void* commandBuffer, void* colorTarget, int targetWidth, int targetHeight);
    void processEvent(void* sdlEvent);
    void syncSurfaceMetrics();
    void refreshFrameInterval();

    static void onGLPresent(int framebufferWidth, int framebufferHeight);
    static void onSwapchainPresent(void* commandBuffer, void* swapchainTexture, void* sceneTexture,
                                   int swapchainWidth, int swapchainHeight);
    static void onDeko3dPresent(void* colorTargetView, int framebufferWidth, int framebufferHeight);
    static void onEvent(void* sdlEvent);

    std::unique_ptr<creact::Host> host_;
    std::string error_;
    Config config_{};
    SurfaceMetrics metrics_{};
    float frameInterval_ = 1.0f / 60.0f;
    bool visible_ = false;
    void (*chainedOnEvent_)(void*) = nullptr;
};

Overlay& overlay();

}  // namespace cr::ui

#endif
