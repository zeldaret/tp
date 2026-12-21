#include <cstdio>

#include <SDL3/SDL.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_hints.h>

#include "rainfall/input/backend/input_backend.h"

#include "cr/core/input/platform.hpp"

#define BIND(action, slot, src, code) bindings[action][slot] = { src, code }

namespace cr::input::platform {

void resetDefaults(rainfall::input::Binding bindings[GC_ACTION_COUNT][2]) {
    for (int i = 0; i < GC_ACTION_COUNT; i++) {
        bindings[i][0] = bindings[i][1] = rainfall::input::bindingNone();
    }

    BIND(GC_A,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_SPACE);
    BIND(GC_A,           1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_SOUTH);
    BIND(GC_B,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_X);
    BIND(GC_B,           1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_EAST);
    BIND(GC_X,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_E);
    BIND(GC_X,           1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_WEST);
    BIND(GC_Y,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_R);
    BIND(GC_Y,           1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_NORTH);
    BIND(GC_L,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_LSHIFT);
    BIND(GC_L,           1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    BIND(GC_R,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_C);
    BIND(GC_R,           1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    BIND(GC_Z,           0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_TAB);
    BIND(GC_Z,           1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    BIND(GC_START,       0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_RETURN);
    BIND(GC_START,       1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_START);
    BIND(GC_DPAD_UP,     0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_UP);
    BIND(GC_DPAD_UP,     1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_DPAD_UP);
    BIND(GC_DPAD_DOWN,   0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_DOWN);
    BIND(GC_DPAD_DOWN,   1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    BIND(GC_DPAD_LEFT,   0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_LEFT);
    BIND(GC_DPAD_LEFT,   1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    BIND(GC_DPAD_RIGHT,  0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_RIGHT);
    BIND(GC_DPAD_RIGHT,  1, rainfall::input::SourceType::GamepadButton,   SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    BIND(GC_STICK_UP,    0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_W);
    BIND(GC_STICK_UP,    1, rainfall::input::SourceType::GamepadAxisNeg, SDL_GAMEPAD_AXIS_LEFTY);
    BIND(GC_STICK_DOWN,  0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_S);
    BIND(GC_STICK_DOWN,  1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_LEFTY);
    BIND(GC_STICK_LEFT,  0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_A);
    BIND(GC_STICK_LEFT,  1, rainfall::input::SourceType::GamepadAxisNeg, SDL_GAMEPAD_AXIS_LEFTX);
    BIND(GC_STICK_RIGHT, 0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_D);
    BIND(GC_STICK_RIGHT, 1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_LEFTX);
    BIND(GC_CSTICK_UP,   0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_I);
    BIND(GC_CSTICK_UP,   1, rainfall::input::SourceType::GamepadAxisNeg, SDL_GAMEPAD_AXIS_RIGHTY);
    BIND(GC_CSTICK_DOWN, 0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_K);
    BIND(GC_CSTICK_DOWN, 1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_RIGHTY);
    BIND(GC_CSTICK_LEFT, 0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_J);
    BIND(GC_CSTICK_LEFT, 1, rainfall::input::SourceType::GamepadAxisNeg, SDL_GAMEPAD_AXIS_RIGHTX);
    BIND(GC_CSTICK_RIGHT,0, rainfall::input::SourceType::Keyboard,         SDL_SCANCODE_L);
    BIND(GC_CSTICK_RIGHT,1, rainfall::input::SourceType::GamepadAxisPos, SDL_GAMEPAD_AXIS_RIGHTX);

#undef BIND
}

const char* getDisplayName(rainfall::input::Binding binding) {
    static char buf[64];
    switch (binding.type) {
        case rainfall::input::SourceType::None:
            return "---";
        case rainfall::input::SourceType::Keyboard: {
            const char* name = SDL_GetScancodeName((SDL_Scancode)binding.code);
            if (name && name[0]) return name;
            snprintf(buf, sizeof(buf), "Key %d", binding.code);
            return buf;
        }
        case rainfall::input::SourceType::GamepadButton: {
            const char* name = SDL_GetGamepadStringForButton((SDL_GamepadButton)binding.code);
            if (name && name[0]) return name;
            snprintf(buf, sizeof(buf), "Btn %d", binding.code);
            return buf;
        }
        case rainfall::input::SourceType::GamepadAxisPos:
        case rainfall::input::SourceType::GamepadAxisNeg: {
            const char* base = SDL_GetGamepadStringForAxis((SDL_GamepadAxis)binding.code);
            snprintf(buf, sizeof(buf), "%s%s",
                base ? base : "Axis",
                binding.type == rainfall::input::SourceType::GamepadAxisPos ? "+" : "-");
            return buf;
        }
        default:
            return "???";
    }
}

bool isListenCandidate(int keyCode) {
    if (keyCode == rainfall::input::kKeyUnknown) return false;
    if (keyCode == SDL_SCANCODE_ESCAPE) return false;
    if (keyCode >= SDL_SCANCODE_F1 && keyCode <= SDL_SCANCODE_F12) return false;
    if (keyCode == SDL_SCANCODE_PRINTSCREEN) return false;
    return true;
}

void applyRuntimeOptions(bool allowBackgroundInput, bool gyro_enabled, bool gyro_use_mouse, float gyro_sensitivity, bool gyro_invert_x, bool gyro_invert_y, bool gyro_roll_mode) {
    bool effectiveInvertX = gyro_invert_x ^ true;
    rainfall::input::registerGyroConfig(gyro_enabled, gyro_sensitivity, effectiveInvertX, gyro_invert_y, gyro_roll_mode);
    rainfall::input::setGyroUseMouse(gyro_use_mouse);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, allowBackgroundInput ? "1" : "0");
}

}
