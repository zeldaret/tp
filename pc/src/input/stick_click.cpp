#include "cr/input/stick_click.hpp"
#include <SDL3/SDL_gamepad.h>

namespace {
bool wasDown = false;
}

namespace cr::input {
bool rightStickClicked() {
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

    bool clicked = down && !wasDown;
    wasDown = down;
    return clicked;
}
}
