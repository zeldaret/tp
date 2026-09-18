#if PLATFORM_ANDROID

#include <rainfall/input/backend/touch/touch_overlay.h>

#include "cr/input/touch/touch_overlay_android.hpp"

static const int kAndroidTouchOverlayDefaultState = 3;

static int g_androidTouchOverlayState = kAndroidTouchOverlayDefaultState;
static int g_androidTouchOverlayUserForced = 0;

void Android_TouchOverlay_Install(void) {
    TouchOverlay_Install();
    Android_TouchOverlay_SetState(kAndroidTouchOverlayDefaultState);
}

void Android_TouchOverlay_Shutdown(void) {
    TouchOverlay_Shutdown();
}

void Android_TouchOverlay_SetVisible(bool visible) {
    Android_TouchOverlay_SetState(visible ? kAndroidTouchOverlayDefaultState : 0);
}

void Android_TouchOverlay_SetState(int state) {
    g_androidTouchOverlayState = state;
    TouchOverlay_SetVisible(state == 2 || state == 3);
}

int Android_TouchOverlay_GetState(void) {
    return g_androidTouchOverlayState;
}

bool Android_TouchOverlay_IsVisible(void) {
    return g_androidTouchOverlayState != 0;
}

void Android_TouchOverlay_SetUserForced(int forced) {
    g_androidTouchOverlayUserForced = forced ? 1 : 0;
}

int Android_TouchOverlay_GetUserForced(void) {
    return g_androidTouchOverlayUserForced;
}

void Android_TouchOverlay_ToggleUserForced(void) {
    Android_TouchOverlay_SetUserForced(g_androidTouchOverlayUserForced ? 0 : 1);
}

#endif
