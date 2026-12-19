#ifndef CR_UI_OVERLAY_HPP
#define CR_UI_OVERLAY_HPP

#include "cr/ui/bridge/router.hpp"
#include "cr/ui/creact_backend.hpp"
#include "cr/ui/game_assets.hpp"
#include "cr/ui/stick_navigation.hpp"
#include "cr/ui/touch_scroll.hpp"

#include "rainfall/render/rf/renderer.h"

#include <creact/creact.hpp>

#include <cstdint>
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace cr::ui {
    inline constexpr std::uint32_t kDefaultToggleKey = 0x0000001bu;

    struct MenuInput {
        bool escape = false;
        bool confirm = false;
        bool capture = false;
        const char *buttonEvent = nullptr;
    };

    class Overlay {
    public:
        struct Config {
            std::filesystem::path assetsRoot;
            std::filesystem::path engineRoot;
            std::filesystem::path bundleCachePath;
            std::uint32_t toggleKey = kDefaultToggleKey;
            int fallbackWidth = 640;
            int fallbackHeight = 480;
        };

        Overlay() = default;

        ~Overlay();

        Overlay(const Overlay &) = delete;

        Overlay &operator=(const Overlay &) = delete;

        void installHooks(rainfall::RendererConfig &config);

        bool open(const Config &config);

        void configure(const Config &config) { config_ = config; }
        bool reopen(const Config &config);

        void close();

        void defer(std::function<void()> task);

        void tick(float dt);

        bool visible() const { return visible_; }

        bool textCapture() const { return textCapture_; }

        void setTextCapture(bool capture) { textCapture_ = capture; }

        void setVisible(bool visible);

        void openMenu(std::string_view screen);

        void closeMenu();

        void pushEvent(std::string_view json);

        void holdOpen(float seconds);

        bool needsRedraw() const;

        void requestRedraw();

        float nextDeadlineSeconds() const;

        float frameIntervalSeconds() const { return frameInterval_; }

        bool opened() const { return host_ != nullptr; }
        const std::filesystem::path &assetsRoot() const { return config_.assetsRoot; }
        const char *error() const { return error_.c_str(); }
        SurfaceMetrics metrics() const { return metrics_; }

    private:
        void presentGL(int framebufferWidth, int framebufferHeight);

        void presentInto(void *commandBuffer, void *colorTarget, int targetWidth, int targetHeight);

        void refreshNativeTextures();

        bool shouldRender() const;

        bool wantsHost() const;

        void pushFreecamState(float dt);

        void processEvent(void *sdlEvent);

        bool handleMenuInput(const MenuInput &input);

        bool acceptInput(const MenuInput &input);

        void navigateWithStick(const creact_event &event, bool menuActive);

        void syncSurfaceMetrics();

        void applySafeArea();

        void refreshFrameInterval();

        void destroyHost();

        void syncCreactMode();
        void runDeferred();

        static void onGLPresent(int framebufferWidth, int framebufferHeight);

        static void onSwapchainPresent(void *commandBuffer, void *swapchainTexture, void *sceneTexture,
                                       int swapchainWidth, int swapchainHeight);

        static void onDeko3dPresent(void *colorTargetView, int framebufferWidth, int framebufferHeight);

        static void onEvent(void *sdlEvent);

        static bool isMenuOpen();

        std::unique_ptr<GameAssetSource> assets_;
        std::unique_ptr<bridge::Router> router_;
        std::unique_ptr<creact::Host> host_;
        TouchScroll touchScroll_;
        StickNavigation stickNavigation_;
        std::mutex hostMutex_;
        std::vector<std::function<void()>> deferred_;
        std::string error_;
        Config config_{};
        SurfaceMetrics metrics_{};
        float frameInterval_ = 1.0f / 60.0f;
        std::uintptr_t collectTexture_ = 0;
        bool visible_ = false;
        bool textCapture_ = false;
        int creactMode_ = -1;
        float fps_ = 0.0f;
        float fpsTimer_ = 0.0f;
        int lastPushedFps_ = -1;
        float freecamTimer_ = 0.0f;
        bool freecamWasActive_ = false;
        std::array<int, 3> freecamLastPosition_ = {0, 0, 0};
        float holdSeconds_ = 0.0f;

        void (*chainedOnEvent_)(void *) = nullptr;
    };

    Overlay &overlay();
} // namespace cr::ui

#endif
