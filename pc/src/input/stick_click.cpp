#include "cr/input/stick_click.hpp"
#ifdef __SWITCH__
#include "rainfall/input/backend/input_backend.h"
#else
#include <SDL3/SDL_gamepad.h>
#endif

namespace {
bool wasDown = false;

#ifdef __SWITCH__
constexpr int switchRightStickButton = 8;
#endif
}

namespace cr::input {
bool rightStickClicked() {
    bool down = false;
#ifdef __SWITCH__
    const int count = rainfall::input::getGamepadDeviceCount();
    for (int i = 0; i < count && !down; i++) {
        down = rainfall::input::gamepadButtonHeld(i, switchRightStickButton);
    }
#else
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids) {
        for (int i = 0; i < count && !down; i++) {
            SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
            down = pad && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK);
        }
        SDL_free(ids);
    }
#endif

    bool clicked = down && !wasDown;
    wasDown = down;
    return clicked;
}
}
