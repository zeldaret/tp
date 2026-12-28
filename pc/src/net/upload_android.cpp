#include "cr/net/http.hpp"

#include <SDL3/SDL_system.h>

#include <jni.h>

#include <algorithm>

namespace cr::net {
    namespace {
        constexpr jsize copyChunkBytes = 1 << 20;

        jboolean reportSent(JNIEnv *, jobject, jlong progress, jlong sent, jlong total) {
            const auto &callback = *reinterpret_cast<const Progress *>(progress);
            return !callback || callback(static_cast<std::uint64_t>(sent), static_cast<std::uint64_t>(total));
        }

        bool failed(JNIEnv *env) {
            if (!env->ExceptionCheck())
                return false;
            env->ExceptionClear();
            return true;
        }

        jbyteArray copyBytes(JNIEnv *env, const std::string &bytes) {
            const auto size = static_cast<jsize>(bytes.size());
            jbyteArray array = env->NewByteArray(size);
            for (jsize offset = 0; array && offset < size; offset += copyChunkBytes)
                env->SetByteArrayRegion(array, offset, std::min(copyChunkBytes, size - offset), reinterpret_cast<const jbyte *>(bytes.data()) + offset);
            return array;
        }

        std::string takeText(JNIEnv *env, jbyteArray bytes) {
            std::string text(static_cast<std::size_t>(env->GetArrayLength(bytes)), '\0');
            env->GetByteArrayRegion(bytes, 0, static_cast<jsize>(text.size()), reinterpret_cast<jbyte *>(text.data()));
            return text;
        }

        Response callUploader(JNIEnv *env, jobject activity, const std::string &url, const std::string &contentType, const std::string &body,
                              const Progress &progress) {
            Response response;
            response.error = "the uploader could not start";

            const jclass activityClass = env->GetObjectClass(activity);
            const JNINativeMethod native = {const_cast<char *>("nativeReportSent"), const_cast<char *>("(JJJ)Z"), reinterpret_cast<void *>(reportSent)};
            const jmethodID method = env->GetMethodID(activityClass, "uploadReport", "(Ljava/lang/String;Ljava/lang/String;[BJ[I)[B");
            if (failed(env) || env->RegisterNatives(activityClass, &native, 1) != JNI_OK) {
                failed(env);
                return response;
            }

            const jbyteArray bytes = copyBytes(env, body);
            const jintArray status = env->NewIntArray(1);
            if (failed(env))
                return response;
            const auto answer = static_cast<jbyteArray>(env->CallObjectMethod(activity, method, env->NewStringUTF(url.c_str()), env->NewStringUTF(contentType.c_str()),
                                                                             bytes, reinterpret_cast<jlong>(&progress), status));
            if (failed(env) || !answer)
                return response;

            jint code = 0;
            env->GetIntArrayRegion(status, 0, 1, &code);
            response.status = code;
            response.body = takeText(env, answer);
            response.error = code == 0 ? response.body : std::string();
            return response;
        }
    }

    bool canUpload() {
        return true;
    }

    Response upload(const std::string &url, const std::string &contentType, const std::string &body, const Progress &progress) {
        auto *env = static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
        if (!env || env->PushLocalFrame(16) != JNI_OK)
            return {0, {}, "the uploader could not start"};

        const auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
        Response response = activity ? callUploader(env, activity, url, contentType, body, progress) : Response{0, {}, "the uploader could not start"};
        env->PopLocalFrame(nullptr);
        return response;
    }
}
