#if PLATFORM_ANDROID

#include <jni.h>

#include <rainfall/input/backend/touch/touch_overlay.h>

#include "cr/input/touch/touch_overlay_android.hpp"

#define CR_TOUCH_JNI(name) \
    Java_org_linifadomra_couragereborn_TouchOverlayView_native##name

extern "C" {

JNIEXPORT void JNICALL CR_TOUCH_JNI(SetScreenSize)(
    JNIEnv*, jobject, jfloat w, jfloat h, jfloat safeL, jfloat safeT, jfloat safeR, jfloat safeB) {
    TouchOverlay_SetScreenSize(w, h, safeL, safeT, safeR, safeB);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchDown)(JNIEnv*, jobject, jint touchId, jfloat x, jfloat y) {
    TouchOverlay_OnTouchDown(touchId, x, y);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchMove)(JNIEnv*, jobject, jint touchId, jfloat x, jfloat y) {
    TouchOverlay_OnTouchMove(touchId, x, y);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchUp)(JNIEnv*, jobject, jint touchId) {
    TouchOverlay_OnTouchUp(touchId);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(ResetState)(JNIEnv*, jobject) {
    TouchOverlay_ResetState();
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(FeedGyro)(JNIEnv*, jobject, jfloat rx, jfloat ry, jfloat dt) {
    TouchOverlay_FeedGyro(rx, ry, dt);
}

JNIEXPORT jint JNICALL CR_TOUCH_JNI(GetControlCount)(JNIEnv*, jobject) {
    return TouchOverlay_GetControlCount();
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(GetControlRect)(
    JNIEnv* env, jobject, jint idx, jfloatArray outRect, jintArray outControlId) {
    TouchOverlay_ControlRect rect{};
    TouchOverlay_GetControlRect(idx, &rect);

    jfloat rectValues[4] = { rect.x, rect.y, rect.w, rect.h };
    env->SetFloatArrayRegion(outRect, 0, 4, rectValues);

    jint controlId = rect.controlId;
    env->SetIntArrayRegion(outControlId, 0, 1, &controlId);
}

JNIEXPORT jboolean JNICALL CR_TOUCH_JNI(IsVisible)(JNIEnv*, jobject) {
    return cr::input::touch::android::IsVisible() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL CR_TOUCH_JNI(GetState)(JNIEnv*, jobject) {
    return cr::input::touch::android::GetState();
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(ToggleUserForced)(JNIEnv*, jobject) {
    cr::input::touch::android::ToggleUserForced();
}

}

#endif
