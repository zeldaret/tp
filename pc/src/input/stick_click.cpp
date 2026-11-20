#include "cr/input/stick_click.hpp"
#ifdef __SWITCH__
#include "rainfall/input/backend/input_backend.h"
#else
#include <SDL3/SDL_gamepad.h>
#endif

namespace {
bool wasDown = false;

#ifdef __SWITCH__
constexpr int kSwitchPad = 0;
constexpr int kRightStickButton = 8;

bool rightStickDown() {
    return rfInputGamepadButtonHeld(kSwitchPad, kRightStickButton);
}
#else
bool rightStickDown() {
    bool down = false;
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids) {
        for (int i = 0; i < count && !down; i++) {
            SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
            down = pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        }
        SDL_free(ids);
    }
    return down;
}
#endif
}

namespace cr::input {
bool rightStickClicked() {
    const bool down = rightStickDown();
    bool clicked = down && !wasDown;
    wasDown = down;
    return clicked;
}
}
