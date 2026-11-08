#include "cr/mod/api/audio.hpp"

#include "cr/mod/context.hpp"
#include "rainfall/audio/audio.h"

#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DEVICE_IO
#define MA_NO_THREADING
#include "../../../external/miniaudio/miniaudio.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

namespace cr::mod::api {
namespace {

int decodeAudioFile(const char* path, std::vector<s16>& outSamples, int* outFrames, int* outChannels) {
    if (!path || !outFrames || !outChannels) return -1;
    ma_decoder_config cfg = ma_decoder_config_init(ma_format_s16, 0, 32000);
    ma_decoder dec;
    if (ma_decoder_init_file(path, &cfg, &dec) != MA_SUCCESS) return -1;

    ma_uint64 total = 0;
    ma_decoder_get_length_in_pcm_frames(&dec, &total);

    int channels = static_cast<int>(dec.outputChannels);
    if (total == 0) total = 1024 * 1024;

    try {
        outSamples.resize(static_cast<size_t>(total * channels));
    } catch (...) {
        ma_decoder_uninit(&dec);
        return -1;
    }

    ma_uint64 read = 0;
    ma_decoder_read_pcm_frames(&dec, outSamples.data(), total, &read);
    ma_decoder_uninit(&dec);

    outSamples.resize(static_cast<size_t>(read * channels));
    *outFrames = static_cast<int>(read);
    *outChannels = channels;
    return 0;
}

std::unordered_map<int, std::string> s_activeHandles;

} // namespace

AudioManager &AudioManager::instance() {
    static AudioManager s_instance;
    return s_instance;
}

int AudioManager::play(const char *path, float volume, bool loop) {
    if (!path || !path[0]) return -1;
    std::vector<s16> samples;
    int frames = 0;
    int channels = 0;

    if (decodeAudioFile(path, samples, &frames, &channels) != 0 || samples.empty()) {
        return -1;
    }

    int handle = PC_SubmitPCM(samples.data(), frames, channels, volume, loop);

    if (handle >= 0) {
        s_activeHandles[handle] = std::string(activeModId());
    }
    return handle;
}

void AudioManager::stop(int handle) {
    PC_StopPCM(handle);
    s_activeHandles.erase(handle);
}

void AudioManager::setVolume(int handle, float volume) {
    PC_SetPCMVolume(handle, volume);
}

bool AudioManager::isPlaying(int handle) const {
    return PC_IsPCMPlaying(handle);
}

void AudioManager::stopAll() {
    PC_StopAllPCM();
    s_activeHandles.clear();
}

void AudioManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    for (auto it = s_activeHandles.begin(); it != s_activeHandles.end();) {
        if (it->second == modId) {
            PC_StopPCM(it->first);
            it = s_activeHandles.erase(it);
        } else {
            ++it;
        }
    }
}

void AudioManager::shutdown() {
    stopAll();
}

int openCourageAudio(lua_State *L) {
    sol::state_view lua(L);
    sol::table audio = lua.create_table();

    audio["play"] = [](sol::this_state s, const char* path, sol::optional<float> vol, sol::optional<bool> loop) -> sol::object {
        int handle = AudioManager::instance().play(path, vol.value_or(1.0f), loop.value_or(false));
        if (handle < 0) return sol::make_object(s, sol::lua_nil);
        return sol::make_object(s, handle);
    };

    audio["stop"] = [](int handle) {
        AudioManager::instance().stop(handle);
    };

    audio["set_volume"] = [](int handle, float volume) {
        AudioManager::instance().setVolume(handle, volume);
    };

    audio["is_playing"] = [](int handle) -> bool {
        return AudioManager::instance().isPlaying(handle);
    };

    audio["stop_all"] = []() {
        AudioManager::instance().stopAll();
    };

    sol::stack::push(L, audio);
    return 1;
}

} // namespace cr::mod::api

