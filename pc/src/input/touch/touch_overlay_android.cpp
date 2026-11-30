#if PLATFORM_ANDROID

#include <rainfall/input/backend/touch/touch_overlay.h>

#include "cr/input/touch/touch_overlay_android.hpp"

namespace cr::input::touch::android {

    namespace {
        constexpr int kDefaultState = 3;

        int gState = kDefaultState;
        int gUserForced = 0;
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

}

#endif
