#include "cr/ui/stick_navigation.hpp"

#include <algorithm>
#include <cstdlib>

namespace cr::ui {
    namespace {
        constexpr int kPressDeflection = 16384;
        constexpr int kReleaseDeflection = 11500;

        creact_event directionEvent(const creact_event &source, creact_event_type type, int button) {
            creact_event event = source;
            event.type = type;
            event.data.gamepad.button = button;
            event.data.gamepad.axis = CREACT_GAMEPAD_AXIS_INVALID;
            event.data.gamepad.value = 0;
            return event;
        }
    } // namespace

    bool StickNavigation::handles(const creact_event &event) {
        return event.type == CREACT_EVENT_GAMEPAD_AXIS &&
               (event.data.gamepad.axis == CREACT_GAMEPAD_AXIS_LEFTX || event.data.gamepad.axis == CREACT_GAMEPAD_AXIS_LEFTY);
    }

    std::vector<creact_event> StickNavigation::update(const creact_event &event, bool menuActive) {
        const creact_gamepad_event &pad = event.data.gamepad;
        const bool otherDevice = pad.device_id != device_;
        if (otherDevice && std::abs(pad.value) < kPressDeflection)
            return {};
        if (otherDevice) {
            device_ = pad.device_id;
            x_ = 0;
            y_ = 0;
        }

        (pad.axis == CREACT_GAMEPAD_AXIS_LEFTX ? x_ : y_) = pad.value;

        if (!menuActive)
            waitForCenter_ = true;
        if (std::max(std::abs(x_), std::abs(y_)) < kReleaseDeflection)
            waitForCenter_ = false;

        const int next = waitForCenter_ ? static_cast<int>(CREACT_GAMEPAD_BUTTON_INVALID) : direction();
        if (next == held_)
            return {};

        std::vector<creact_event> events;
        if (held_ != CREACT_GAMEPAD_BUTTON_INVALID)
            events.push_back(directionEvent(event, CREACT_EVENT_GAMEPAD_BUTTON_UP, held_));
        if (next != CREACT_GAMEPAD_BUTTON_INVALID)
            events.push_back(directionEvent(event, CREACT_EVENT_GAMEPAD_BUTTON_DOWN, next));
        held_ = next;
        return events;
    }

    int StickNavigation::direction() const {
        const int horizontal = x_ < 0 ? CREACT_GAMEPAD_BUTTON_DPAD_LEFT : CREACT_GAMEPAD_BUTTON_DPAD_RIGHT;
        const int vertical = y_ < 0 ? CREACT_GAMEPAD_BUTTON_DPAD_UP : CREACT_GAMEPAD_BUTTON_DPAD_DOWN;
        const int strongest = std::abs(x_) > std::abs(y_) ? horizontal : vertical;

        const int current = deflection(held_);
        if (current >= kReleaseDeflection && deflection(strongest) * 2 < current * 3)
            return held_;

        return deflection(strongest) >= kPressDeflection ? strongest : static_cast<int>(CREACT_GAMEPAD_BUTTON_INVALID);
    }

    int StickNavigation::deflection(int button) const {
        switch (button) {
            case CREACT_GAMEPAD_BUTTON_DPAD_UP:
                return -y_;
            case CREACT_GAMEPAD_BUTTON_DPAD_DOWN:
                return y_;
            case CREACT_GAMEPAD_BUTTON_DPAD_LEFT:
                return -x_;
            case CREACT_GAMEPAD_BUTTON_DPAD_RIGHT:
                return x_;
            default:
                return 0;
        }
    }
} // namespace cr::ui
