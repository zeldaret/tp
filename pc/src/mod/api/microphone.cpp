#include "cr/mod/api/microphone.hpp"

#include <SDL3/SDL.h>
#include <opus.h>

#include "rainfall/audio/audio.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

// MINIAUDIO used for ma_resampler
#define MA_NO_DEVICE_IO
#define MA_NO_THREADING
#include "../../../external/miniaudio/miniaudio.h"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace cr::mod::api::microphone {

namespace {

constexpr int kSampleRate = 48000;
constexpr int kChannels = 1;
constexpr int kFrameMs = 20;
constexpr int kFrameSamples = kSampleRate / 1000 * kFrameMs; // 960
constexpr int kBitrate = 32000;
constexpr int kMaxPacketBytes = 1275;     // max size of a single Opus packet
constexpr size_t kMaxQueuedPackets = 100; // ~2s; drop oldest beyond this

struct State {
    bool initialized = false;
    bool audioSubsystemOwned = false;

    SDL_AudioStream* stream = nullptr;
    OpusEncoder* encoder = nullptr;

    // accumulates incoming samples until a full Opus frame is available
    std::vector<float> pending;

    std::deque<std::vector<uint8_t>> packets;

    // submit() may be called from the SDL audio thread or externally
    std::mutex mutex;
};

State g;

constexpr int kGameSampleRate = 32000;   // mixer expects s16 @ 32 kHz (see audio.cpp)
constexpr int kMaxDecodeSamples = 5760;  // 120 ms @ 48 kHz, Opus max frame

constexpr size_t kPrebufferSamples = kGameSampleRate / 1000 * 60;     // 60 ms before playback starts
constexpr size_t kMaxBufferedSamples = kGameSampleRate / 1000 * 200;  // cap latency at 200 ms

struct Speaker {
    OpusDecoder* decoder = nullptr;
    ma_resampler resampler{};
    bool resamplerReady = false;

    int sourceHandle = -1;
    float volume = -1.0f;

    // Jjitter buffer
    std::mutex bufMutex;
    std::deque<s16> buffer; // mono, 32 kHz
    bool primed = false;

    ~Speaker() {
        // remove the source first so the mixer can no longer call into us
        if (sourceHandle >= 0) PC_RemovePCMSource(sourceHandle);
        if (resamplerReady) ma_resampler_uninit(&resampler, nullptr);
        if (decoder) opus_decoder_destroy(decoder);
    }
};

void speakerSource(void* user, s16* out, int numStereoFrames) {
    auto* sp = static_cast<Speaker*>(user);
    std::lock_guard<std::mutex> lock(sp->bufMutex);

    if (!sp->primed && sp->buffer.size() >= kPrebufferSamples) sp->primed = true;

    for (int i = 0; i < numStereoFrames; ++i) {
        s16 s = 0;
        if (sp->primed) {
            if (!sp->buffer.empty()) {
                s = sp->buffer.front();
                sp->buffer.pop_front();
            } else {
                sp->primed = false; // underrun
            }
        }
        out[i * 2] = s;
        out[i * 2 + 1] = s;
    }
}

std::unordered_map<int, std::unique_ptr<Speaker>> speakers;

Speaker* getSpeaker(int id) {
    auto it = speakers.find(id);
    if (it != speakers.end()) return it->second.get();

    auto sp = std::make_unique<Speaker>();

    int err = 0;
    sp->decoder = opus_decoder_create(kSampleRate, kChannels, &err);
    if (err != OPUS_OK || !sp->decoder) {
        SDL_Log("microphone: opus_decoder_create failed: %s", opus_strerror(err));
        return nullptr;
    }

    ma_resampler_config cfg = ma_resampler_config_init(
        ma_format_f32, kChannels, kSampleRate, kGameSampleRate, ma_resample_algorithm_linear);
    if (ma_resampler_init(&cfg, nullptr, &sp->resampler) != MA_SUCCESS) {
        SDL_Log("microphone: ma_resampler_init failed");
        return nullptr;
    }
    sp->resamplerReady = true;

    sp->sourceHandle = PC_AddPCMSource(speakerSource, sp.get());
    if (sp->sourceHandle < 0) {
        SDL_Log("microphone: PC_AddPCMSource failed");
        return nullptr;
    }

    Speaker* raw = sp.get();
    speakers[id] = std::move(sp);
    return raw;
}

// must be called with g.mutex held
void encodePending() {
    while (g.pending.size() >= static_cast<size_t>(kFrameSamples)) {
        std::vector<uint8_t> packet(kMaxPacketBytes);
        const int bytes = opus_encode_float(g.encoder, g.pending.data(), kFrameSamples,
                                            packet.data(), static_cast<opus_int32>(packet.size()));
        if (bytes > 0) {
            packet.resize(static_cast<size_t>(bytes));
            g.packets.push_back(std::move(packet));
            while (g.packets.size() > kMaxQueuedPackets) {
                g.packets.pop_front();
            }
        } else if (bytes < 0) {
            SDL_Log("microphone: opus_encode_float failed: %s", opus_strerror(bytes));
        }
        g.pending.erase(g.pending.begin(), g.pending.begin() + kFrameSamples);
    }
}

// feeds raw mic PCM (mono, 48 kHz, float) into the encoder
void submitSamples(const float* samples, int sampleCount) {
    if (!samples || sampleCount <= 0) return;

    std::lock_guard<std::mutex> lock(g.mutex);
    if (!g.encoder) return;

    g.pending.insert(g.pending.end(), samples, samples + sampleCount);
    encodePending();
}

void SDLCALL captureCallback(void* /*userdata*/, SDL_AudioStream* stream,
                             int additionalAmount, int /*totalAmount*/) {
    if (additionalAmount <= 0) return;

    std::vector<float> buffer(static_cast<size_t>(additionalAmount) / sizeof(float));
    const int got = SDL_GetAudioStreamData(stream, buffer.data(),
                                           static_cast<int>(buffer.size() * sizeof(float)));
    if (got <= 0) return;

    submitSamples(buffer.data(), got / static_cast<int>(sizeof(float)));
}

} // namespace

bool init() {
    if (g.initialized) return true;

    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            SDL_Log("microphone: SDL_InitSubSystem(AUDIO) failed: %s", SDL_GetError());
            return false;
        }
        g.audioSubsystemOwned = true;
    }

    int opusErr = 0;
    g.encoder = opus_encoder_create(kSampleRate, kChannels, OPUS_APPLICATION_VOIP, &opusErr);
    if (opusErr != OPUS_OK || !g.encoder) {
        SDL_Log("microphone: opus_encoder_create failed: %s", opus_strerror(opusErr));
        g.encoder = nullptr;
        shutdown();
        return false;
    }
    opus_encoder_ctl(g.encoder, OPUS_SET_BITRATE(kBitrate));
    opus_encoder_ctl(g.encoder, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
    opus_encoder_ctl(g.encoder, OPUS_SET_INBAND_FEC(1));
    opus_encoder_ctl(g.encoder, OPUS_SET_PACKET_LOSS_PERC(10));

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = kChannels;
    spec.freq = kSampleRate;

    // TODO: allow switching input device
    g.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_RECORDING, &spec,
                                         captureCallback, nullptr);
    if (!g.stream) {
        SDL_Log("microphone: SDL_OpenAudioDeviceStream failed: %s", SDL_GetError());
        shutdown();
        return false;
    }

    g.pending.reserve(kFrameSamples * 2);
    g.initialized = true;

    // devices start paused, so resume them
    if (!SDL_ResumeAudioStreamDevice(g.stream)) {
        SDL_Log("microphone: SDL_ResumeAudioStreamDevice failed: %s", SDL_GetError());
        shutdown();
        return false;
    }

    return true;
}

void shutdown() {
    // destroy the stream first so the callback can no longer fire
    if (g.stream) {
        SDL_DestroyAudioStream(g.stream); // closes the underlying device
        g.stream = nullptr;
    }

    {
        std::lock_guard<std::mutex> lock(g.mutex);
        if (g.encoder) {
            opus_encoder_destroy(g.encoder);
            g.encoder = nullptr;
        }
        g.pending.clear();
        g.packets.clear();
    }

    speakers.clear();

    if (g.audioSubsystemOwned) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        g.audioSubsystemOwned = false;
    }

    g.initialized = false;
}

int playPacket(int speakerId, const uint8_t* data, int size, float volume) {
    if (size < 0 || (size > 0 && !data)) return -1;

    Speaker* sp = getSpeaker(speakerId);
    if (!sp) return -1;

    float pcm48[kMaxDecodeSamples];
    const bool plc = (size == 0);
    const int decoded = opus_decode_float(sp->decoder, plc ? nullptr : data, size, pcm48,
                                          plc ? kFrameSamples : kMaxDecodeSamples, 0);
    if (decoded <= 0) {
        if (decoded < 0) SDL_Log("microphone: opus_decode_float failed: %s", opus_strerror(decoded));
        return -1;
    }

    // 48 kHz -> 32 kHz
    ma_uint64 inFrames = static_cast<ma_uint64>(decoded);
    ma_uint64 outFrames = 0;
    if (ma_resampler_get_expected_output_frame_count(&sp->resampler, inFrames, &outFrames) != MA_SUCCESS ||
        outFrames == 0) {
        return -1;
    }

    std::vector<float> pcm32(static_cast<size_t>(outFrames));
    ma_uint64 inUsed = inFrames;
    if (ma_resampler_process_pcm_frames(&sp->resampler, pcm48, &inUsed, pcm32.data(), &outFrames) != MA_SUCCESS ||
        outFrames == 0) {
        return -1;
    }

    // float -> s16, appended to the jitter buffer
    {
        std::lock_guard<std::mutex> lock(sp->bufMutex);
        for (ma_uint64 i = 0; i < outFrames; ++i) {
            const float v = std::clamp(pcm32[static_cast<size_t>(i)], -1.0f, 1.0f);
            sp->buffer.push_back(static_cast<s16>(v * 32767.0f));
        }
        while (sp->buffer.size() > kMaxBufferedSamples) sp->buffer.pop_front();
    }

    if (sp->volume != volume) {
        PC_SetPCMSourceVolume(sp->sourceHandle, volume);
        sp->volume = volume;
    }

    return sp->sourceHandle;
}

void releaseSpeaker(int speakerId) {
    speakers.erase(speakerId);
}

std::vector<uint8_t> getNextPacket() {
    std::lock_guard<std::mutex> lock(g.mutex);
    if (g.packets.empty()) return {};

    std::vector<uint8_t> packet = std::move(g.packets.front());
    g.packets.pop_front();
    return packet;
}

} // namespace cr::mod::api::microphone

namespace cr::mod::api {

int openCourageMicrophone(lua_State *L) {
    sol::state_view lua(L);
    sol::table mic = lua.create_table();

    mic["init"] = []() -> bool {
        return microphone::init();
    };

    mic["shutdown"] = []() {
        microphone::shutdown();
    };

    mic["get_next_packet"] = [](sol::this_state s) -> sol::object {
        std::vector<uint8_t> packet = microphone::getNextPacket();
        if (packet.empty()) return sol::make_object(s, sol::lua_nil);
        return sol::make_object(
            s, std::string(reinterpret_cast<const char *>(packet.data()), packet.size()));
    };

    mic["play_packet"] = [](sol::this_state s, int speakerId, sol::optional<std::string> packet,
                            sol::optional<float> volume) -> sol::object {
        const float vol = volume.value_or(1.0f);
        int handle;
        if (packet && !packet->empty()) {
            handle = microphone::playPacket(
                speakerId, reinterpret_cast<const uint8_t *>(packet->data()),
                static_cast<int>(packet->size()), vol);
        } else {
            handle = microphone::playPacket(speakerId, nullptr, 0, vol);
        }
        if (handle < 0) return sol::make_object(s, sol::lua_nil);
        return sol::make_object(s, handle);
    };

    mic["release_speaker"] = [](int speakerId) {
        microphone::releaseSpeaker(speakerId);
    };

    sol::stack::push(L, mic);
    return 1;
}

} // namespace cr::mod::api
