#ifndef CR_UI_TOUCH_SCROLL_HPP
#define CR_UI_TOUCH_SCROLL_HPP

#include <creact/creact.hpp>
#include <creact/creact_event.h>

#include <cstdint>

namespace cr::ui {
    class TouchScroll {
    public:
        void deliver(creact::Host &host, const creact_event &event, float windowDensity, float dragThreshold);

    private:
        enum class Mode { Idle, Pending, Scrolling, Passthrough };

        void press(const creact_event &event);

        void move(creact::Host &host, const creact_event &event, float windowDensity, float dragThreshold);

        void release(creact::Host &host, const creact_event &event);

        Mode decide(creact::Host &host, const creact_event &event, float dragThreshold) const;

        void follow(creact::Host &host, const creact_event &event, float windowDensity);

        void fling(creact::Host &host, const creact_event &event);

        bool scrollAtStart(creact::Host &host, float notches) const;

        bool scrollableAtStart(creact::Host &host) const;

        Mode mode_ = Mode::Idle;
        creact_event down_{};
        float lastY_ = 0.0f;
        std::uint64_t lastTimestamp_ = 0;
        float velocity_ = 0.0f;
    };
} // namespace cr::ui

#endif
