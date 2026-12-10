#include "cr/ui/overlay.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/core/settings/settings.hpp"
#include "cr/freecam/freecam.hpp"
#include "cr/ui/collect_model.hpp"
#include "cr/ui/game_images.hpp"
#include "cr/ui/screenshots.hpp"
#include "cr/ui/session.hpp"
#include "cr/ui/creact_log.hpp"
#include "cr/mod/runtime.hpp"
#if PC_MOD
#include "cr/modbrowser/images.hpp"
#endif
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <creact/creact_sdl.h>

#include <rainfall/heap_diag.h>
#include <rainfall/input/hooks.h>

#include <SDL3/SDL.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>

static_assert(cr::ui::kDefaultToggleKey == SDLK_ESCAPE,
              "kDefaultToggleKey must stay in sync with SDLK_ESCAPE");

namespace cr::ui {
    namespace {
        float uiScale() {
            return std::clamp(::Config::game.creact_ui_scale.value, 0.5f, 2.0f);
        }

        constexpr float kFreecamStateSeconds = 0.1f;

        std::string menuOpenEventJson(std::string_view screen) {
            const nlohmann::json event = {{"type", "menu/open"}, {"screen", screen}};
            return event.dump();
        }

        bool isEscapeEvent(const SDL_Event *ev, std::uint32_t toggleKey) {
            if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
                return toggleKey != 0 && ev->key.key == toggleKey;
            return ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && ev->gbutton.button == SDL_GAMEPAD_BUTTON_BACK;
        }

        bool isConfirmEvent(const SDL_Event *ev) {
            if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
                return ev->key.key == SDLK_RETURN || ev->key.key == SDLK_SPACE || ev->key.key == SDLK_KP_ENTER;
            if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                return ev->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || ev->gbutton.button == SDL_GAMEPAD_BUTTON_START;
            return false;
        }

        const char *menuButtonEvent(const SDL_Event *ev) {
            if (ev->type != SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                return nullptr;
            switch (ev->gbutton.button) {
                case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                    return R"({"type":"input/prev"})";
                case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                    return R"({"type":"input/next"})";
                case SDL_GAMEPAD_BUTTON_NORTH:
                    return R"({"type":"input/extra"})";
                default:
                    return nullptr;
            }
        }

        bool isScreenshotEvent(const SDL_Event *ev) {
            return ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.key == SDLK_F12;
        }

        bool isCaptureInput(const SDL_Event *ev) {
            switch (ev->type) {
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                    return true;
                case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                    return std::abs(static_cast<int>(ev->gaxis.value)) > SDL_JOYSTICK_AXIS_MAX / 2;
                default:
                    return false;
            }
        }
    } // namespace

    Overlay &overlay() {
        static Overlay instance;
        return instance;
    }

    Overlay::~Overlay() {
        close();
    }

    void Overlay::installHooks(rainfall::RendererConfig &config) {
        chainedOnEvent_ = config.onEvent;
        config.onEvent = &Overlay::onEvent;
        config.onGLPresentOverlay = &Overlay::onGLPresent;
        config.onSwapchainOverlay = &Overlay::onSwapchainPresent;
        config.onDeko3dPresentOverlay = &Overlay::onDeko3dPresent;
        rainfall::input::registerPauseQuery(&Overlay::isMenuOpen);
    }

    bool Overlay::open(const Config &config) {
        if (host_)
            return true;

        if (!rainfall::renderer::isInitialized()) {
            error_ = "rainfall renderer is not initialized";
            return false;
        }

        config_ = config;
        installCreactLogBridge();

        creact::Host::CreateInfo info;
        if (!describeRainfallBackend(info, error_))
            return false;

        metrics_ = readSurfaceMetrics(uiScale());

        info.logicalWidth = metrics_.valid() ? metrics_.logicalWidth : config_.fallbackWidth;
        info.logicalHeight = metrics_.valid() ? metrics_.logicalHeight : config_.fallbackHeight;
        info.deviceScale = metrics_.scale;
        info.assetsRoot = config_.assetsRoot.string();
        assets_ = std::make_unique<GameAssetSource>(config_.assetsRoot, config_.engineRoot);
        info.assetSource = assets_.get();
        info.resolveGLTexture = [](const std::string &name) { return collectModel::resolve(name); };
        info.resolveNativeTexture = [](const std::string &name) {
            return reinterpret_cast<void *>(collectModel::resolve(name));
        };
        if (!config_.bundleCachePath.empty())
            info.bundleCachePath = config_.bundleCachePath.string();

        router_ = std::make_unique<bridge::Router>();
        info.router = router_.get();

        host_ = std::make_unique<creact::Host>(info);
        if (!host_->ok()) {
            error_ = host_->lastError();
            if (error_.empty())
                error_ = "creact host failed to initialize";
            host_.reset();
            router_.reset();
            assets_.reset();
            return false;
        }

        refreshFrameInterval();
        router_->attach(host_.get());
        host_->setOpen(visible_ || ::Config::display.fps_counter.value);

        LOG_INFO("creact overlay ready: backend={} assets={} logical={}x{} scale={:.2f}",
                 rainfall::renderer::getBackend(), config_.assetsRoot.string().c_str(), metrics_.logicalWidth,
                 metrics_.logicalHeight, metrics_.scale);
        return true;
    }

    void Overlay::refreshFrameInterval() {
        const float refresh = readDisplayRefreshRate();
        frameInterval_ = refresh > 0.0f ? 1.0f / refresh : 1.0f / 60.0f;
    }

    void Overlay::destroyHost() {
        rainfall::renderthread::waitIdle();
        host_.reset();
        router_.reset();
        assets_.reset();
    }

    bool Overlay::reopen(const Config &config) {
        if (router_)
            router_->cancelCapture();
        destroyHost();
        collectTexture_ = 0;
        return open(config);
    }

    void Overlay::close() {
        destroyHost();
        visible_ = false;
    }

    void Overlay::defer(std::function<void()> task) {
        deferred_.push_back(std::move(task));
    }

    void Overlay::runDeferred() {
        std::vector<std::function<void()>> tasks = std::move(deferred_);
        deferred_.clear();
        for (const std::function<void()> &task: tasks)
            task();
    }

    void Overlay::setVisible(bool visible) {
        if (visible_ == visible)
            return;
        visible_ = visible;
        if (!visible_) {
            if (router_)
                router_->cancelCapture();
            settings::save();
        }
        if (host_) {
            host_->setOpen(wantsHost());
            host_->requestRedraw();
        }
    }

    void Overlay::openMenu(std::string_view screen) {
        if (!host_)
            return;
        setVisible(true);
        input::SetGameInputBlocked(input::InputBlocker::Menu, true);
        pushEvent(menuOpenEventJson(screen));
    }

    void Overlay::closeMenu() {
        input::SetGameInputBlocked(input::InputBlocker::Menu, false);
        setVisible(false);
        pushEvent(R"({"type":"menu/close"})");
    }

    void Overlay::pushEvent(std::string_view json) {
        if (host_)
            host_->pushEvent(json);
    }

    bool Overlay::wantsHost() const {
        if (visible_)
            return true;
        if (phase() != Phase::Game)
            return false;
        return ::Config::display.fps_counter.value || mod::uiHasActivePopups() || freecam::active();
    }

    bool Overlay::shouldRender() const {
        return host_ && wantsHost();
    }

    bool Overlay::needsRedraw() const {
        return shouldRender() && host_->needsRedraw();
    }

    void Overlay::requestRedraw() {
        if (host_)
            host_->requestRedraw();
    }

    float Overlay::nextDeadlineSeconds() const {
        if (!shouldRender())
            return std::numeric_limits<float>::infinity();
        return host_->nextDeadlineSeconds();
    }

    void Overlay::syncCreactMode() {
        const int mode = ::Config::game.creact_mode.value;
        if (mode == creactMode_)
            return;
        creactMode_ = mode;

        if (mode == CREACT_DISABLED) {
            if (!host_)
                return;
            if (phase() == Phase::Boot)
                enterGame();
            closeMenu();
            close();
            return;
        }

        if (host_ || config_.assetsRoot.empty())
            return;
        if (!open(config_)) {
            LOG_ERROR("creact overlay failed to open: {}", error());
            return;
        }
        if (phase() == Phase::Game)
            defer([this] { openMenu("/pause"); });
    }

    void Overlay::tick(float dt) {
        runDeferred();
        syncCreactMode();
        if (!host_)
            return;

        const std::lock_guard<std::mutex> lock(hostMutex_);
        if (dt > 0.0f) {
            const float instant = 1.0f / dt;
            fps_ = fps_ == 0.0f ? instant : fps_ + (instant - fps_) * 0.1f;
        }

        if (::Config::display.fps_counter.value && phase() == Phase::Game) {
            fpsTimer_ += dt;
            if (fpsTimer_ >= 0.25f) {
                fpsTimer_ = 0.0f;
                const int rounded = static_cast<int>(std::round(fps_));
                if (rounded != lastPushedFps_) {
                    lastPushedFps_ = rounded;
                    pushEvent(R"({"type":"game/fps","fps":)" + std::to_string(rounded) + "}");
                }
            }
        }

        pushFreecamState(dt);
        host_->setOpen(wantsHost());

        syncSurfaceMetrics();
        router_->tick(dt);
        host_->tick(dt);
        if (gameImages::buildPending())
            requestRedraw();
    }

    void Overlay::pushFreecamState(float dt) {
        const bool active = freecam::active();
        freecamTimer_ += dt;
        const freecam::Position position = freecam::position();
        const std::array<int, 3> rounded = {static_cast<int>(std::lround(position.x)), static_cast<int>(std::lround(position.y)), static_cast<int>(std::lround(position.z))};
        const bool moved = active && rounded != freecamLastPosition_;
        if (active == freecamWasActive_ && !(moved && freecamTimer_ >= kFreecamStateSeconds))
            return;
        freecamTimer_ = 0.0f;
        freecamWasActive_ = active;
        freecamLastPosition_ = rounded;
        const nlohmann::json event = {{"type", "freecam/state"}, {"active", active}, {"x", rounded[0]}, {"y", rounded[1]}, {"z", rounded[2]}};
        pushEvent(event.dump());
    }

    void Overlay::syncSurfaceMetrics() {
        const SurfaceMetrics current = readSurfaceMetrics(uiScale());
        if (!current.valid() || current == metrics_)
            return;

        metrics_ = current;
        refreshFrameInterval();
        host_->resize(metrics_.logicalWidth, metrics_.logicalHeight, metrics_.scale);
    }

    void Overlay::presentGL(int framebufferWidth, int framebufferHeight) {
        if (!shouldRender())
            return;
        if (framebufferWidth <= 0 || framebufferHeight <= 0)
            return;
        const std::lock_guard<std::mutex> lock(hostMutex_);
        refreshNativeTextures();
        host_->renderFrame(framebufferWidth, framebufferHeight);
    }

    void Overlay::presentInto(void *commandBuffer, void *colorTarget, int targetWidth,
                              int targetHeight) {
        if (!shouldRender() || !colorTarget)
            return;
        if (targetWidth <= 0 || targetHeight <= 0)
            return;
        const std::lock_guard<std::mutex> lock(hostMutex_);
        refreshNativeTextures();
        host_->renderInto(commandBuffer, colorTarget, targetWidth, targetHeight);
    }

    void Overlay::refreshNativeTextures() {
        for (const std::string &asset: gameImages::takeFinished())
            host_->invalidateTexture(asset);
#if PC_MOD
        for (const std::string &asset: modbrowser::images::takeFinished())
            host_->invalidateTexture(asset);
#endif

        const std::uintptr_t texture = collectModel::texture();
        if (texture == collectTexture_)
            return;
        collectTexture_ = texture;
        host_->invalidateTexture(std::string(collectModel::kImageName));
    }

    bool Overlay::handleMenuKey(const void *sdlEvent) {
        if (!host_)
            return false;

        const SDL_Event *ev = static_cast<const SDL_Event *>(sdlEvent);
        const bool booting = phase() == Phase::Boot;

        if (isEscapeEvent(ev, config_.toggleKey)) {
            if (booting || visible_)
                pushEvent(R"({"type":"input/escape"})");
            else
                openMenu("/pause");
            return true;
        }

        if (booting || visible_) {
            if (const char *event = menuButtonEvent(ev))
                pushEvent(event);
        }

        if ((booting || visible_) && isConfirmEvent(ev))
            pushEvent(R"({"type":"input/confirm"})");
        return false;
    }

    void Overlay::processEvent(void *sdlEvent) {
        const SDL_Event *ev = static_cast<const SDL_Event *>(sdlEvent);
        if (!ev)
            return;

        if (isScreenshotEvent(ev)) {
            screenshots::capture();
            return;
        }

        if (router_ && router_->capturingInput() && isCaptureInput(ev)) {
            if (isEscapeEvent(ev, config_.toggleKey))
                router_->cancelCapture();
            return;
        }

        if (handleMenuKey(ev))
            return;

        if (!host_ || !visible_)
            return;

        creact_event translated;
        if (!creact_event_from_sdl(ev, metrics_.windowDensity, &translated))
            return;

        const std::lock_guard<std::mutex> lock(hostMutex_);
        host_->handleEvent(translated);
    }

    void Overlay::onGLPresent(int framebufferWidth, int framebufferHeight) {
        overlay().presentGL(framebufferWidth, framebufferHeight);
    }

    void Overlay::onSwapchainPresent(void *commandBuffer, void *swapchainTexture, void *,
                                     int swapchainWidth, int swapchainHeight) {
        overlay().presentInto(commandBuffer, swapchainTexture, swapchainWidth, swapchainHeight);
    }

    void Overlay::onDeko3dPresent(void *colorTargetView, int framebufferWidth, int framebufferHeight) {
        overlay().presentInto(nullptr, colorTargetView, framebufferWidth, framebufferHeight);
    }

    bool Overlay::isMenuOpen() {
        return overlay().visible();
    }

    void Overlay::onEvent(void *sdlEvent) {
        Overlay &self = overlay();
        if (self.chainedOnEvent_)
            self.chainedOnEvent_(sdlEvent);
        self.processEvent(sdlEvent);
    }
} // namespace cr::ui
