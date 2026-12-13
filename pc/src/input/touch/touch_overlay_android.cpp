#if PLATFORM_ANDROID

#include <SDL3/SDL_joystick.h>
#include <rainfall/input/backend/touch/touch_overlay.h>
#include <rainfall/input/gamepad.h>
#include <rainfall/input/input.hpp>

#include "cr/input/touch/touch_overlay_android.hpp"

namespace cr::input::touch::android {

    namespace {
        constexpr int kDefaultState = 3;

        int gState = kDefaultState;
        int gUserForced = 0;

        bool isVirtualGamepad(int device) {
            return rainfall::input::gamepadIsConnected(device) &&
                   SDL_IsJoystickVirtual(static_cast<SDL_JoystickID>(rainfall::input::gamepadIdForSlot(device)));
        }
    }

    void Install() {
        rainfall::touchOverlay::install();
        SetState(kDefaultState);
    }

    void Shutdown() {
        rainfall::touchOverlay::shutdown();
    }

    void SetVisible(bool visible) {
        SetState(visible ? kDefaultState : 0);
    }

    void SetState(int state) {
        gState = state;
        rainfall::touchOverlay::setVisible(state == 2 || state == 3);
    }

    int GetState() {
        return gState;
    }

    bool IsVisible() {
        return gState != 0;
    }

    void SetUserForced(int forced) {
        gUserForced = forced ? 1 : 0;
    }

    int GetUserForced() {
        return gUserForced;
    }

    void ToggleUserForced() {
        SetUserForced(gUserForced ? 0 : 1);
    }

    bool IsPhysicalGamepad(int device) {
        return rainfall::input::gamepadIsConnected(device) && !isVirtualGamepad(device);
    }

    void Update() {
        int physical = -1;
        int touchPad = -1;
        for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
            if (physical < 0 && IsPhysicalGamepad(device)) {
                physical = device;
            } else if (touchPad < 0 && isVirtualGamepad(device)) {
                touchPad = device;
            }
        }

        const int preferred = physical >= 0 ? physical : touchPad;
        if (preferred > 0) {
            rainfall::input::swapGamepadSlots(0, preferred);
        }

        if (gState == 0) {
            return;
        }
        const int state = physical < 0 ? kDefaultState : (gUserForced ? 2 : 1);
        if (state != gState) {
            SetState(state);
        }
    }

}

#endif
