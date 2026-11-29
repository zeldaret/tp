#include <cstdio>

#include "rainfall/input/backend/input_backend.h"

#include "cr/core/input/platform.hpp"

namespace {

enum SwitchButton {
    BUTTON_B           = 0,
    BUTTON_A           = 1,
    BUTTON_Y           = 2,
    BUTTON_X           = 3,
    BUTTON_MINUS       = 4,
    BUTTON_HOME        = 5,
    BUTTON_PLUS        = 6,
    BUTTON_LEFT_STICK  = 7,
    BUTTON_RIGHT_STICK = 8,
    BUTTON_L           = 9,
    BUTTON_R           = 10,
    BUTTON_DPAD_UP     = 11,
    BUTTON_DPAD_DOWN   = 12,
    BUTTON_DPAD_LEFT   = 13,
    BUTTON_DPAD_RIGHT  = 14,
};

enum SwitchAxis {
    AXIS_LEFT_X  = 0,
    AXIS_LEFT_Y  = 1,
    AXIS_RIGHT_X = 2,
    AXIS_RIGHT_Y = 3,
    AXIS_ZL      = 4,
    AXIS_ZR      = 5,
};

const char* buttonName(int button) {
    switch (button) {
        case BUTTON_B:           return "B";
        case BUTTON_A:           return "A";
        case BUTTON_Y:           return "Y";
        case BUTTON_X:           return "X";
        case BUTTON_MINUS:       return "Minus";
        case BUTTON_HOME:        return "Home";
        case BUTTON_PLUS:        return "Plus";
        case BUTTON_LEFT_STICK:  return "Left Stick";
        case BUTTON_RIGHT_STICK: return "Right Stick";
        case BUTTON_L:           return "L";
        case BUTTON_R:           return "R";
        case BUTTON_DPAD_UP:     return "D-Pad Up";
        case BUTTON_DPAD_DOWN:   return "D-Pad Down";
        case BUTTON_DPAD_LEFT:   return "D-Pad Left";
        case BUTTON_DPAD_RIGHT:  return "D-Pad Right";
        default:                 return nullptr;
    }
}

const char* axisName(int axis) {
    switch (axis) {
        case AXIS_LEFT_X:  return "Left Stick X";
        case AXIS_LEFT_Y:  return "Left Stick Y";
        case AXIS_RIGHT_X: return "Right Stick X";
        case AXIS_RIGHT_Y: return "Right Stick Y";
        case AXIS_ZL:      return "ZL";
        case AXIS_ZR:      return "ZR";
        default:           return "Axis";
    }
}

}

#define BIND(action, slot, src, code) bindings[action][slot] = { src, code }

namespace cr::input::platform {

void resetDefaults(rainfall::input::Binding bindings[GC_ACTION_COUNT][2]) {
    for (int action = 0; action < GC_ACTION_COUNT; action++) {
        bindings[action][0] = bindings[action][1] = rainfall::input::bindingNone();
    }

    BIND(GC_A,            0, rainfall::input::SourceType::GamepadButton,   BUTTON_A);
    BIND(GC_B,            0, rainfall::input::SourceType::GamepadButton,   BUTTON_B);
    BIND(GC_X,            0, rainfall::input::SourceType::GamepadButton,   BUTTON_X);
    BIND(GC_Y,            0, rainfall::input::SourceType::GamepadButton,   BUTTON_Y);
    BIND(GC_L,            0, rainfall::input::SourceType::GamepadAxisPos, AXIS_ZL);
    BIND(GC_L,            1, rainfall::input::SourceType::GamepadButton,   BUTTON_L);
    BIND(GC_R,            0, rainfall::input::SourceType::GamepadAxisPos, AXIS_ZR);
    BIND(GC_Z,            0, rainfall::input::SourceType::GamepadButton,   BUTTON_R);
    BIND(GC_START,        0, rainfall::input::SourceType::GamepadButton,   BUTTON_PLUS);
    BIND(GC_DPAD_UP,      0, rainfall::input::SourceType::GamepadButton,   BUTTON_DPAD_UP);
    BIND(GC_DPAD_DOWN,    0, rainfall::input::SourceType::GamepadButton,   BUTTON_DPAD_DOWN);
    BIND(GC_DPAD_LEFT,    0, rainfall::input::SourceType::GamepadButton,   BUTTON_DPAD_LEFT);
    BIND(GC_DPAD_RIGHT,   0, rainfall::input::SourceType::GamepadButton,   BUTTON_DPAD_RIGHT);
    BIND(GC_STICK_UP,     0, rainfall::input::SourceType::GamepadAxisNeg, AXIS_LEFT_Y);
    BIND(GC_STICK_DOWN,   0, rainfall::input::SourceType::GamepadAxisPos, AXIS_LEFT_Y);
    BIND(GC_STICK_LEFT,   0, rainfall::input::SourceType::GamepadAxisNeg, AXIS_LEFT_X);
    BIND(GC_STICK_RIGHT,  0, rainfall::input::SourceType::GamepadAxisPos, AXIS_LEFT_X);
    BIND(GC_CSTICK_UP,    0, rainfall::input::SourceType::GamepadAxisNeg, AXIS_RIGHT_Y);
    BIND(GC_CSTICK_DOWN,  0, rainfall::input::SourceType::GamepadAxisPos, AXIS_RIGHT_Y);
    BIND(GC_CSTICK_LEFT,  0, rainfall::input::SourceType::GamepadAxisNeg, AXIS_RIGHT_X);
    BIND(GC_CSTICK_RIGHT, 0, rainfall::input::SourceType::GamepadAxisPos, AXIS_RIGHT_X);

#undef BIND
}

const char* getDisplayName(rainfall::input::Binding binding) {
    static char buf[64];
    switch (binding.type) {
        case rainfall::input::SourceType::None:
            return "---";
        case rainfall::input::SourceType::Keyboard:
            snprintf(buf, sizeof(buf), "Key %d", binding.code);
            return buf;
        case rainfall::input::SourceType::GamepadButton: {
            const char* name = buttonName(binding.code);
            if (name) return name;
            snprintf(buf, sizeof(buf), "Btn %d", binding.code);
            return buf;
        }
        case rainfall::input::SourceType::GamepadAxisPos:
        case rainfall::input::SourceType::GamepadAxisNeg:
            snprintf(buf, sizeof(buf), "%s%s",
                axisName(binding.code),
                binding.type == rainfall::input::SourceType::GamepadAxisPos ? "+" : "-");
            return buf;
        default:
            return "???";
    }
}

bool isListenCandidate(int keyCode) {
    (void)keyCode;
    return false;
}

void applyRuntimeOptions(bool allowBackgroundInput, bool gyro_enabled, bool gyro_use_mouse, float gyro_sensitivity, bool gyro_invert_x, bool gyro_invert_y, bool gyro_roll_mode) {
    (void)allowBackgroundInput;
    (void)gyro_use_mouse;

    bool effectiveInvertX = gyro_invert_x ^ true;
    rainfall::input::registerGyroConfig(gyro_enabled, gyro_sensitivity, effectiveInvertX, gyro_invert_y, gyro_roll_mode);
}

}
