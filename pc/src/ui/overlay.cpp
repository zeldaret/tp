#include "cr/ui/overlay.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/core/settings/settings.hpp"
#include "cr/freecam/freecam.hpp"
#include "cr/report/screen.hpp"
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

#ifdef __SWITCH__
#include <creact/creact_event.h>
#include <rainfall/input/backend/input_backend.h>
#else
#include <creact/creact_sdl.h>
#endif
#include <creact/modules/svg_raster.hpp>

#include <rainfall/heap_diag.h>
#include <rainfall/input/hooks.h>

#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>

#ifndef __SWITCH__
static_assert(cr::ui::kDefaultToggleKey == SDLK_ESCAPE,
              "kDefaultToggleKey must stay in sync with SDLK_ESCAPE");
#endif

namespace cr::ui {
    namespace {
        float uiScale() {
            return std::clamp(::Config::game.creact_ui_scale.value, 0.5f, 2.0f);
        }

        constexpr std::string_view kPauseScreen = "/pause";
        constexpr float kTouchSlopDp = 10.0f;
        constexpr float kFreecamStateSeconds = 0.1f;

        std::string menuOpenEventJson(std::string_view screen) {
            const nlohmann::json event = {{"type", "menu/open"}, {"screen", screen}};
            return event.dump();
        }

        creact_event pointerLeaveEvent() {
            creact_event event{};
            event.type = CREACT_EVENT_POINTER_LEAVE;
            return event;
        }

        const char *menuButtonReleaseEvent(int button) {
            return button == CREACT_GAMEPAD_BUTTON_NORTH ? R"({"type":"input/extra-release"})" : nullptr;
        }

        int padConfirmButton();
        int padCancelButton();

        const char *menuButtonEvent(int button) {
            if (button == padConfirmButton() || button == padCancelButton())
                return nullptr;
            switch (button) {
                case CREACT_GAMEPAD_BUTTON_LEFT_SHOULDER:
                    return R"({"type":"input/prev"})";
                case CREACT_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                    return R"({"type":"input/next"})";
                case CREACT_GAMEPAD_BUTTON_NORTH:
                    return R"({"type":"input/extra"})";
                default:
                    return nullptr;
            }
        }

#ifdef __SWITCH__
        constexpr int kPadDevice = 0;
        constexpr int kPadButtonCount = 15;
        constexpr int kPadAxisCount = 4;
        constexpr int kPadAxisMax = 32767;

        std::array<bool, kPadButtonCount> sPadButtons{};
        std::array<int, kPadAxisCount> sPadAxes{};

        int nintendoLayoutButton(int padButton) {
            switch (padButton) {
                case CREACT_GAMEPAD_BUTTON_SOUTH:
                    return CREACT_GAMEPAD_BUTTON_EAST;
                case CREACT_GAMEPAD_BUTTON_EAST:
                    return CREACT_GAMEPAD_BUTTON_SOUTH;
                default:
                    return padButton;
            }
        }

        creact_event gamepadEvent(creact_event_type type, int button, int axis, int value) {
            creact_event event{};
            event.type = type;
            event.data.gamepad.device_id = kPadDevice;
            event.data.gamepad.button = button;
            event.data.gamepad.axis = axis;
            event.data.gamepad.value = value;
            return event;
        }

        std::vector<creact_event> pollGamepadEvents() {
            std::vector<creact_event> events;

            for (int padButton = 0; padButton < kPadButtonCount; ++padButton) {
                const bool held = rainfall::input::gamepadButtonHeld(kPadDevice, padButton);
                if (held == sPadButtons[padButton])
                    continue;
                sPadButtons[padButton] = held;
                events.push_back(gamepadEvent(held ? CREACT_EVENT_GAMEPAD_BUTTON_DOWN : CREACT_EVENT_GAMEPAD_BUTTON_UP,
                                              nintendoLayoutButton(padButton), CREACT_GAMEPAD_AXIS_INVALID, 0));
            }

            for (int axis = 0; axis < kPadAxisCount; ++axis) {
                const int value = static_cast<int>(std::lround(rainfall::input::gamepadAxisValue(kPadDevice, axis) * kPadAxisMax));
                if (value == sPadAxes[axis])
                    continue;
                sPadAxes[axis] = value;
                events.push_back(gamepadEvent(CREACT_EVENT_GAMEPAD_AXIS, CREACT_GAMEPAD_BUTTON_INVALID, axis, value));
            }

            return events;
        }

        MenuInput menuInputFromGamepad(const creact_event &event) {
            MenuInput input;
            if (event.type == CREACT_EVENT_GAMEPAD_AXIS) {
                input.capture = std::abs(event.data.gamepad.value) > kPadAxisMax / 2;
                return input;
            }
            if (event.type == CREACT_EVENT_GAMEPAD_BUTTON_UP) {
                input.buttonEvent = menuButtonReleaseEvent(event.data.gamepad.button);
                return input;
            }
            if (event.type != CREACT_EVENT_GAMEPAD_BUTTON_DOWN)
                return input;

            const int button = event.data.gamepad.button;
            input.capture = true;
            input.escape = button == CREACT_GAMEPAD_BUTTON_BACK;
            input.confirm = button == padConfirmButton() || button == CREACT_GAMEPAD_BUTTON_START;
            input.buttonEvent = menuButtonEvent(button);
            return input;
        }
#else
        bool isEscapeEvent(const SDL_Event *ev, std::uint32_t toggleKey) {
            if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
                return toggleKey != 0 && ev->key.key == toggleKey;
            return ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && ev->gbutton.button == SDL_GAMEPAD_BUTTON_BACK;
        }

        bool isConfirmEvent(const SDL_Event *ev) {
            if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
                return ev->key.key == SDLK_RETURN || ev->key.key == SDLK_SPACE || ev->key.key == SDLK_KP_ENTER;
            if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                return ev->gbutton.button == padConfirmButton() || ev->gbutton.button == SDL_GAMEPAD_BUTTON_START;
            return false;
        }

        bool isScreenshotEvent(const SDL_Event *ev) {
            if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat)
                return ev->key.key == SDLK_F12;
            if (ev->type == SDL_EVENT_KEY_UP)
                return ev->key.scancode == SDL_SCANCODE_PRINTSCREEN;
            return false;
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

        bool isButtonPress(const SDL_Event *ev) {
            return ev->type == SDL_EVENT_KEY_DOWN || ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        }

        bool isMouseInput(const SDL_Event *ev) {
            switch (ev->type) {
                case SDL_EVENT_MOUSE_MOTION:
                    return ev->motion.xrel != 0.0f || ev->motion.yrel != 0.0f;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_WHEEL:
                    return true;
                default:
                    return false;
            }
        }

        std::array<bool, SDL_GAMEPAD_AXIS_COUNT> sAxisHeld{};

        bool isAxisPress(const SDL_GamepadAxisEvent &axis) {
            const bool held = std::abs(static_cast<int>(axis.value)) > SDL_JOYSTICK_AXIS_MAX / 2;
            const bool wasHeld = std::exchange(sAxisHeld[axis.axis], held);
            return held && !wasHeld;
        }

        bool isControllerInput(const SDL_Event *ev) {
            if (ev->type == SDL_EVENT_GAMEPAD_AXIS_MOTION)
                return isAxisPress(ev->gaxis);
            return ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        }

        void updateMouseCursor(const SDL_Event *ev) {
            if (isMouseInput(ev))
                SDL_ShowCursor();
            else if (isControllerInput(ev))
                SDL_HideCursor();
        }

        creact_event pointerMoveEvent(const creact_scroll_event &scroll) {
            creact_event event{};
            event.type = CREACT_EVENT_POINTER_MOVE;
            event.data.pointer.x = scroll.x;
            event.data.pointer.y = scroll.y;
            event.data.pointer.button = CREACT_POINTER_BUTTON_NONE;
            return event;
        }

        bool isTouchEvent(const SDL_Event *ev) {
            switch (ev->type) {
                case SDL_EVENT_FINGER_DOWN:
                case SDL_EVENT_FINGER_UP:
                case SDL_EVENT_FINGER_MOTION:
                case SDL_EVENT_FINGER_CANCELED:
                    return true;
                default:
                    return false;
            }
        }

        bool freecamHudShown() {
            return phase() == Phase::Game && freecam::active();
        }

        MenuInput menuInputFromSdl(const SDL_Event *ev, std::uint32_t toggleKey) {
            MenuInput input;
            input.escape = isEscapeEvent(ev, toggleKey);
            input.confirm = isConfirmEvent(ev);
            input.capture = isCaptureInput(ev);
            if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
                input.buttonEvent = menuButtonEvent(ev->gbutton.button);
            else if (ev->type == SDL_EVENT_GAMEPAD_BUTTON_UP)
                input.buttonEvent = menuButtonReleaseEvent(ev->gbutton.button);
            return input;
        }
#endif

        int menuButton(int action, int fallback) {
#ifdef __SWITCH__
            const int bound = ::Config::input.gamepadButtonFor(action, -1);
            return bound < 0 ? fallback : nintendoLayoutButton(bound);
#else
            return ::Config::input.gamepadButtonFor(action, fallback);
#endif
        }

        int padConfirmButton() {
            return menuButton(GC_A, CREACT_GAMEPAD_BUTTON_SOUTH);
        }

        int padCancelButton() {
            return menuButton(GC_B, CREACT_GAMEPAD_BUTTON_EAST);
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
        info.conventions.touchSlopPx = kTouchSlopDp * readDisplayContentScale();
        info.availableModules = {creact::svgRaster()};
        info.assetsRoot = config_.assetsRoot.string();
        assets_ = std::make_unique<GameAssetSource>(config_.assetsRoot, config_.engineRoot);
        info.assetSource = assets_.get();
        info.resolveButton = [](creact_button_role role) -> int32_t {
            if (role == CREACT_BUTTON_ROLE_CONFIRM)
                return padConfirmButton();
            if (role == CREACT_BUTTON_ROLE_CANCEL)
                return padCancelButton();
            return -1;
        };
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
            LOG_ERROR("creact UI shaders are read from {}", (config_.engineRoot / "shaders").string().c_str());
            host_.reset();
            router_.reset();
            assets_.reset();
            return false;
        }

        refreshFrameInterval();
        applySafeArea();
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
        if (phase() == Phase::Game && !visible_ && screen == kPauseScreen)
            report::screen::capture();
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

    void Overlay::holdOpen(float seconds) {
        if (seconds > holdSeconds_)
            holdSeconds_ = seconds;
    }

    bool Overlay::wantsHost() const {
        if (visible_)
            return true;
        if (phase() != Phase::Game)
            return false;
        return holdSeconds_ > 0.0f || ::Config::display.fps_counter.value || mod::uiHasActivePopups() || freecam::active();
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
        if (phase() == Phase::Crash)
            return;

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
            defer([this] { openMenu(kPauseScreen); });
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
        holdSeconds_ = holdSeconds_ > dt ? holdSeconds_ - dt : 0.0f;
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
        applySafeArea();
    }

    void Overlay::applySafeArea() {
        const Insets &safe = metrics_.safeArea;
        host_->setSafeArea(safe.top, safe.right, safe.bottom, safe.left);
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
        if (report::screen::takeChanged())
            host_->invalidateTexture(std::string(report::screen::kImageName));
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

    bool Overlay::handleMenuInput(const MenuInput &input) {
        if (!host_)
            return false;

        const bool booting = phase() == Phase::Boot;

        if (input.escape) {
            if (booting || visible_)
                pushEvent(R"({"type":"input/escape"})");
            else
                openMenu(kPauseScreen);
            return true;
        }

        if ((booting || visible_) && input.buttonEvent)
            pushEvent(input.buttonEvent);

        if ((booting || visible_) && input.confirm)
            pushEvent(R"({"type":"input/confirm"})");
        return false;
    }

    bool Overlay::acceptInput(const MenuInput &input) {
        if (textCapture_ && host_)
            return true;

        if (router_ && router_->capturingInput() && input.capture) {
            if (input.escape)
                router_->cancelCapture();
            return false;
        }

        if (handleMenuInput(input))
            return false;

        return host_ && visible_;
    }

    void Overlay::navigateWithStick(const creact_event &event, bool menuActive) {
        const std::vector<creact_event> events = stickNavigation_.update(event, menuActive);
        if (!host_ || events.empty())
            return;

        const std::lock_guard<std::mutex> lock(hostMutex_);
        for (const creact_event &navigation: events) {
            if (navigation.type == CREACT_EVENT_GAMEPAD_BUTTON_DOWN)
                host_->handleEvent(pointerLeaveEvent());
            host_->handleEvent(navigation);
        }
    }

#ifdef __SWITCH__
    void Overlay::processEvent(void *) {
        for (const creact_event &event: pollGamepadEvents()) {
            const bool accepted = acceptInput(menuInputFromGamepad(event));
            if (event.type == CREACT_EVENT_GAMEPAD_AXIS && router_ && router_->holdsSticks()) {
                if (StickNavigation::handles(event))
                    navigateWithStick(event, false);
                continue;
            }
            if (StickNavigation::handles(event)) {
                navigateWithStick(event, accepted);
                continue;
            }
            if (!accepted)
                continue;

            const std::lock_guard<std::mutex> lock(hostMutex_);
            host_->handleEvent(event);
        }
    }
#else
    void Overlay::processEvent(void *sdlEvent) {
        const SDL_Event *ev = static_cast<const SDL_Event *>(sdlEvent);
        if (!ev)
            return;

        updateMouseCursor(ev);

        if (isScreenshotEvent(ev)) {
            screenshots::capture();
            return;
        }

        const bool accepted = acceptInput(menuInputFromSdl(ev, config_.toggleKey));
        if (host_ && visible_ && isButtonPress(ev)) {
            const std::lock_guard<std::mutex> lock(hostMutex_);
            host_->handleEvent(pointerLeaveEvent());
        }

        const bool hudTouch = host_ && isTouchEvent(ev) && freecamHudShown();
        const bool stickMoved = ev->type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
        if (!accepted && !hudTouch && !stickMoved)
            return;

        creact_event translated;
        if (!creact_event_from_sdl(ev, metrics_.windowDensity, &translated))
            return;

        if (translated.type == CREACT_EVENT_GAMEPAD_AXIS && router_ && router_->holdsSticks()) {
            if (StickNavigation::handles(translated))
                navigateWithStick(translated, false);
            return;
        }

        if (StickNavigation::handles(translated)) {
            navigateWithStick(translated, accepted);
            return;
        }
        if (!accepted && !hudTouch)
            return;

        const std::lock_guard<std::mutex> lock(hostMutex_);
        if (translated.type == CREACT_EVENT_SCROLL)
            host_->handleEvent(pointerMoveEvent(translated.data.scroll));
        host_->handleEvent(translated);
    }
#endif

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
        if (self.chainedOnEvent_ && !self.textCapture_)
            self.chainedOnEvent_(sdlEvent);
        self.processEvent(sdlEvent);
    }
} // namespace cr::ui
