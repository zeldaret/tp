#include "cr/boot/assets/impl/asset_source_android.hpp"

#include "cr/boot/assets/setup.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/utility/log.hpp"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

#include <jni.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>

CR_FILENAME_LOGGER();

namespace {

struct IsoPickResult {
    char mPath[512]{};
    std::atomic<bool> mDone{false};
    bool mCancelled = false;
};

IsoPickResult gIsoPick;

std::string ResolvePickedPath(const char* raw) {
    if (!raw) {
        return {};
    }
    if (std::strncmp(raw, "fd:", 3) == 0) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "/proc/self/fd/%s", raw + 3);
        return buf;
    }
    return raw;
}

bool RequestIsoPicker() {
    JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (!env || !activity) {
        LOG_ERROR("No Android JNI environment available; cannot open the disc image picker.");
        return false;
    }

    bool dispatched = false;
    jclass activityClass = env->GetObjectClass(activity);
    jmethodID method = env->GetMethodID(activityClass, "openIsoPicker", "()V");
    if (method) {
        env->CallVoidMethod(activity, method);
        dispatched = !env->ExceptionCheck();
        if (!dispatched) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }
    } else {
        env->ExceptionClear();
        LOG_ERROR("MainActivity.openIsoPicker() is not present in this build; "
                  "no disc image can be selected on device.");
    }

    env->DeleteLocalRef(activityClass);
    env->DeleteLocalRef(activity);
    return dispatched;
}

}

extern "C" JNIEXPORT void JNICALL
Java_org_linifadomra_couragereborn_MainActivity_nativeNotifyIsoPicked(
    JNIEnv* env, jobject, jstring path) {
    if (!path) {
        gIsoPick.mCancelled = true;
        gIsoPick.mDone.store(true, std::memory_order_release);
        return;
    }

    const char* chars = env->GetStringUTFChars(path, nullptr);
    gIsoPick.mCancelled = (chars == nullptr || chars[0] == '\0');
    if (!gIsoPick.mCancelled) {
        std::snprintf(gIsoPick.mPath, sizeof(gIsoPick.mPath), "%s", chars);
    }
    if (chars) {
        env->ReleaseStringUTFChars(path, chars);
    }
    gIsoPick.mDone.store(true, std::memory_order_release);
}

namespace cr::boot::assets::impl {

    AssetSourceAndroid::AssetSourceAndroid(cr::platform::IPlatform& platform)
        : mPlatform(platform) {}

    bool AssetSourceAndroid::EnsureDataDirectory() {
        Config::paths.data_path.value = Paths::GetWriteDir();
        Paths::EnsureDirectory(Paths::GetUserDir());
        Config::WriteConfig();
        return true;
    }

    bool AssetSourceAndroid::AcquireDiscImage(std::string& outPath) {
        while (true) {
            gIsoPick.mPath[0] = '\0';
            gIsoPick.mCancelled = false;
            gIsoPick.mDone.store(false, std::memory_order_release);

            if (!RequestIsoPicker()) {
                mPlatform.ShowSimpleMessageBox(
                    cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
                    GAME_TITLE,
                    "Game assets not found and this build cannot open a file picker.\n\n"
                    "Copy an extracted game folder into the app storage directory instead.",
                    nullptr);
                return false;
            }

            while (!gIsoPick.mDone.load(std::memory_order_acquire)) {
                mPlatform.PumpEvents();
                mPlatform.Delay(10);
            }

            if (gIsoPick.mCancelled) {
                LOG_INFO("User cancelled file selection.");
                return false;
            }

            const std::string resolved = ResolvePickedPath(gIsoPick.mPath);
            if (!resolved.empty() && cr::boot::assets::IsValidDiscImage(resolved.c_str())) {
                LOG_INFO("Selected ISO: {}", resolved);
                outPath = resolved;
                return true;
            }

            mPlatform.ShowSimpleMessageBox(
                cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
                "Invalid ISO",
                "Not a recognized Twilight Princess disc image.\n"
                "Supported formats: ISO, CISO, GCZ, WIA, RVZ, WBFS, NFS, TGC\n\n"
                "Please select the correct file.",
                nullptr);
        }
    }
}
