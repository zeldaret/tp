#include "cr/ui/touch_scroll.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace cr::ui {
    namespace {
        constexpr float kWheelImpulsePerNotch = 900.0f;
        constexpr float kScrollDamping = 7.5f;
        constexpr float kDistancePerNotch = kWheelImpulsePerNotch / kScrollDamping;
        constexpr float kVelocitySmoothing = 0.6f;
        constexpr float kFlingIdleSeconds = 0.08f;
        constexpr float kMaxFlingSpeed = 4000.0f;

        float secondsBetween(std::uint64_t earlierNs, std::uint64_t laterNs) {
            if (laterNs <= earlierNs)
                return 0.0f;
            return static_cast<float>(laterNs - earlierNs) * 1e-9f;
        }
    } // namespace

    void TouchScroll::deliver(creact::Host &host, const creact_event &event, float windowDensity, float dragThreshold) {
        if (mode_ != Mode::Idle && event.data.pointer.pointer_id != down_.data.pointer.pointer_id) {
            host.handleEvent(event);
            return;
        }

        switch (event.type) {
            case CREACT_EVENT_TOUCH_DOWN:
                press(event);
                return;
            case CREACT_EVENT_TOUCH_MOVE:
                move(host, event, windowDensity, dragThreshold);
                return;
            case CREACT_EVENT_TOUCH_UP:
            case CREACT_EVENT_TOUCH_CANCEL:
                release(host, event);
                return;
            default:
                host.handleEvent(event);
                return;
        }
    }

    void TouchScroll::press(const creact_event &event) {
        mode_ = Mode::Pending;
        down_ = event;
        lastY_ = event.data.pointer.y;
        lastTimestamp_ = event.timestamp_ns;
        velocity_ = 0.0f;
    }

    void TouchScroll::move(creact::Host &host, const creact_event &event, float windowDensity, float dragThreshold) {
        if (mode_ == Mode::Pending) {
            mode_ = decide(host, event, dragThreshold);
            if (mode_ == Mode::Passthrough)
                host.handleEvent(down_);
        }

        if (mode_ == Mode::Scrolling) {
            follow(host, event, windowDensity);
            return;
        }

        if (mode_ != Mode::Pending)
            host.handleEvent(event);
    }

    void TouchScroll::release(creact::Host &host, const creact_event &event) {
        const Mode mode = std::exchange(mode_, Mode::Idle);
        if (mode == Mode::Scrolling) {
            if (event.type == CREACT_EVENT_TOUCH_UP)
                fling(host, event);
            return;
        }

        if (mode == Mode::Pending) {
            if (event.type == CREACT_EVENT_TOUCH_CANCEL)
                return;
            host.handleEvent(down_);
        }

        host.handleEvent(event);
    }

    TouchScroll::Mode TouchScroll::decide(creact::Host &host, const creact_event &event, float dragThreshold) const {
        const float dx = event.data.pointer.x - down_.data.pointer.x;
        const float dy = event.data.pointer.y - down_.data.pointer.y;
        if (std::max(std::abs(dx), std::abs(dy)) < dragThreshold)
            return Mode::Pending;
        if (std::abs(dy) <= std::abs(dx) || !scrollableAtStart(host))
            return Mode::Passthrough;
        return Mode::Scrolling;
    }

    void TouchScroll::follow(creact::Host &host, const creact_event &event, float windowDensity) {
        const float distance = (event.data.pointer.y - lastY_) / windowDensity;
        const float seconds = secondsBetween(lastTimestamp_, event.timestamp_ns);
        if (seconds > 0.0f)
            velocity_ = velocity_ * kVelocitySmoothing + (distance / seconds) * (1.0f - kVelocitySmoothing);

        lastY_ = event.data.pointer.y;
        lastTimestamp_ = event.timestamp_ns;
        scrollAtStart(host, distance / kDistancePerNotch);
    }

    void TouchScroll::fling(creact::Host &host, const creact_event &event) {
        if (secondsBetween(lastTimestamp_, event.timestamp_ns) > kFlingIdleSeconds)
            return;

        const float speed = std::clamp(velocity_, -kMaxFlingSpeed, kMaxFlingSpeed);
        scrollAtStart(host, speed / kWheelImpulsePerNotch);
    }

    bool TouchScroll::scrollAtStart(creact::Host &host, float notches) const {
        creact_event scroll{};
        scroll.type = CREACT_EVENT_SCROLL;
        scroll.surface_id = down_.surface_id;
        scroll.timestamp_ns = lastTimestamp_;
        scroll.data.scroll.x = down_.data.pointer.x;
        scroll.data.scroll.y = down_.data.pointer.y;
        scroll.data.scroll.delta_y = notches;
        return host.handleEvent(scroll);
    }

    bool TouchScroll::scrollableAtStart(creact::Host &host) const {
        return scrollAtStart(host, 0.0f);
    }
} // namespace cr::ui
