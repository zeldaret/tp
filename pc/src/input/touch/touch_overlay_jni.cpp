#if PLATFORM_ANDROID

#include <jni.h>

#include <rainfall/input/backend/touch/touch_overlay.h>

#include "cr/input/touch/touch_overlay_android.hpp"
#include "cr/ui/overlay.hpp"

#define CR_TOUCH_JNI(name) \
    Java_org_linifadomra_couragereborn_TouchOverlayView_native##name

extern "C" {

JNIEXPORT void JNICALL CR_TOUCH_JNI(SetScreenSize)(
    JNIEnv*, jobject, jfloat w, jfloat h, jfloat safeL, jfloat safeT, jfloat safeR, jfloat safeB) {
    rainfall::touchOverlay::setScreenSize(w, h, safeL, safeT, safeR, safeB);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchDown)(JNIEnv*, jobject, jint touchId, jfloat x, jfloat y) {
    rainfall::touchOverlay::onTouchDown(touchId, x, y);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchMove)(JNIEnv*, jobject, jint touchId, jfloat x, jfloat y) {
    rainfall::touchOverlay::onTouchMove(touchId, x, y);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(TouchUp)(JNIEnv*, jobject, jint touchId) {
    rainfall::touchOverlay::onTouchUp(touchId);
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(ResetState)(JNIEnv*, jobject) {
    rainfall::touchOverlay::resetState();
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(FeedGyro)(JNIEnv*, jobject, jfloat rx, jfloat ry, jfloat dt) {
    rainfall::touchOverlay::feedGyro(rx, ry, dt);
}

JNIEXPORT jint JNICALL CR_TOUCH_JNI(GetControlCount)(JNIEnv*, jobject) {
    return rainfall::touchOverlay::getControlCount();
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(GetControlRect)(
    JNIEnv* env, jobject, jint idx, jfloatArray outRect, jintArray outControlId) {
    TouchOverlay_ControlRect rect{};
    rainfall::touchOverlay::getControlRect(idx, &rect);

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

JNIEXPORT jboolean JNICALL CR_TOUCH_JNI(IsMenuOpen)(JNIEnv*, jobject) {
    return cr::ui::overlay().visible() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL CR_TOUCH_JNI(ToggleUserForced)(JNIEnv*, jobject) {
    cr::input::touch::android::ToggleUserForced();
}

}

#endif
