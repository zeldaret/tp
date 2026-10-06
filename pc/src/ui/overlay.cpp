#include "cr/ui/overlay.hpp"

#include "cr/ui/creact_log.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <creact/creact_sdl.h>

#include <SDL3/SDL.h>

#include <limits>

static_assert(cr::ui::kDefaultToggleKey == SDLK_ESCAPE,
              "kDefaultToggleKey must stay in sync with SDLK_ESCAPE");

namespace cr::ui {

Overlay& overlay() {
    static Overlay instance;
    return instance;
}

Overlay::~Overlay() {
    close();
}

void Overlay::installHooks(RFRendererConfig& config) {
    chainedOnEvent_ = config.onEvent;
    config.onEvent = &Overlay::onEvent;
    config.onGLPresentOverlay = &Overlay::onGLPresent;
    config.onSwapchainOverlay = &Overlay::onSwapchainPresent;
    config.onDeko3dPresentOverlay = &Overlay::onDeko3dPresent;
}

bool Overlay::open(const Config& config) {
    if (host_)
        return true;

    if (!rfRendererIsInitialized()) {
        error_ = "rainfall renderer is not initialized";
        return false;
    }

    config_ = config;
    installCreactLogBridge();

    creact::Host::CreateInfo info;
    if (!describeRainfallBackend(info, error_))
        return false;

    metrics_ = readSurfaceMetrics();

    info.logicalWidth = metrics_.valid() ? metrics_.logicalWidth : config_.fallbackWidth;
    info.logicalHeight = metrics_.valid() ? metrics_.logicalHeight : config_.fallbackHeight;
    info.deviceScale = metrics_.scale;
    info.assetsRoot = config_.assetsRoot.string();
    if (!config_.bundleCachePath.empty())
        info.bundleCachePath = config_.bundleCachePath.string();

    host_ = std::make_unique<creact::Host>(info);
    if (!host_->ok()) {
        error_ = host_->lastError();
        if (error_.empty())
            error_ = "creact host failed to initialize";
        host_.reset();
        return false;
    }

    refreshFrameInterval();
    host_->setOpen(visible_);

    LOG_INFO("creact overlay ready: backend={} assets={} logical={}x{} scale={:.2f}",
             rfRendererGetBackend(), config_.assetsRoot.string().c_str(), metrics_.logicalWidth,
             metrics_.logicalHeight, metrics_.scale);
    return true;
}

void Overlay::close() {
    host_.reset();
    visible_ = false;
}

void Overlay::setVisible(bool visible) {
    if (visible_ == visible)
        return;
    visible_ = visible;
    if (host_) {
        host_->setOpen(visible_);
        host_->requestRedraw();
    }
}

bool Overlay::needsRedraw() const {
    return host_ && visible_ && host_->needsRedraw();
}

float Overlay::nextDeadlineSeconds() const {
    if (!host_ || !visible_)
        return std::numeric_limits<float>::infinity();
    return host_->nextDeadlineSeconds();
}

void Overlay::tick(float dt) {
    if (!host_)
        return;
    syncSurfaceMetrics();
    host_->tick(dt);
}

void Overlay::syncSurfaceMetrics() {
    const SurfaceMetrics current = readSurfaceMetrics();
    if (!current.valid() || current == metrics_)
        return;

    metrics_ = current;
    refreshFrameInterval();
    host_->resize(metrics_.logicalWidth, metrics_.logicalHeight, metrics_.scale);
}

void Overlay::refreshFrameInterval() {
    const float refresh = readDisplayRefreshRate();
    frameInterval_ = refresh > 0.0f ? 1.0f / refresh : 1.0f / 60.0f;
}

void Overlay::presentGL(int framebufferWidth, int framebufferHeight) {
    if (!host_ || !visible_)
        return;
    if (framebufferWidth <= 0 || framebufferHeight <= 0)
        return;
    host_->renderFrame(framebufferWidth, framebufferHeight);
}

void Overlay::presentInto(void* commandBuffer, void* colorTarget, int targetWidth,
                          int targetHeight) {
    if (!host_ || !visible_ || !colorTarget)
        return;
    if (targetWidth <= 0 || targetHeight <= 0)
        return;
    host_->renderInto(commandBuffer, colorTarget, targetWidth, targetHeight);
}

void Overlay::processEvent(void* sdlEvent) {
    const SDL_Event* ev = static_cast<const SDL_Event*>(sdlEvent);
    if (!ev)
        return;

    if (config_.toggleKey != 0 && ev->type == SDL_EVENT_KEY_DOWN &&
        ev->key.key == config_.toggleKey && !ev->key.repeat)
    {
        toggle();
        return;
    }

    if (!host_ || !visible_)
        return;

    creact_event translated;
    if (!creact_event_from_sdl(ev, metrics_.scale, &translated))
        return;

    host_->handleEvent(translated);
}

void Overlay::onGLPresent(int framebufferWidth, int framebufferHeight) {
    overlay().presentGL(framebufferWidth, framebufferHeight);
}

void Overlay::onSwapchainPresent(void* commandBuffer, void* swapchainTexture, void*,
                                 int swapchainWidth, int swapchainHeight) {
    overlay().presentInto(commandBuffer, swapchainTexture, swapchainWidth, swapchainHeight);
}

void Overlay::onDeko3dPresent(void* colorTargetView, int framebufferWidth, int framebufferHeight) {
    overlay().presentInto(nullptr, colorTargetView, framebufferWidth, framebufferHeight);
}

void Overlay::onEvent(void* sdlEvent) {
    Overlay& self = overlay();
    if (self.chainedOnEvent_)
        self.chainedOnEvent_(sdlEvent);
    self.processEvent(sdlEvent);
}

}  // namespace cr::ui
