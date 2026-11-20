#include "cr/mod/api/microphone.hpp"

#include <SDL3/SDL.h>
#include <opus.h>

#include "cr/mod/context.hpp"
#include "rainfall/audio/audio.h"
#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

// MINIAUDIO used for ma_resampler
#include "miniaudio_config.hpp"

#include <array>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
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
constexpr float kSilenceDb = -90.0f;      // floor for volume level readings
constexpr float kMaxInputGain = 4.0f;     // +12 dB
constexpr int kGateHoldFrames = 10;       // keep transmitting 200 ms after the level drops below the threshold

struct PacketSlot {
    uint16_t size = 0;
    uint8_t data[kMaxPacketBytes];
};

struct State {
    bool initialized = false;

    SDL_AudioStream* stream = nullptr;
    OpusEncoder* encoder = nullptr;

    // accumulates incoming samples until a full Opus frame is available
    std::vector<float> pending;

    // fixed ring of encoded packets
    std::array<PacketSlot, kMaxQueuedPackets> ring;
    size_t ringHead = 0; // oldest packet
    size_t ringCount = 0;

    // submit() may be called from the SDL audio thread or externally
    std::mutex mutex;

    // input processing
    std::atomic<float> inputGain{1.0f};
    std::atomic<float> thresholdDb{kSilenceDb};
    std::atomic<float> levelDb{kSilenceDb};  // last frame's level after gain, for UI meters
    std::atomic<bool> transmitting{false};    // gate was open on the last frame

    int gateHoldFrames = 0; // guarded by mutex

    std::atomic<bool> enabled{true};

    // raw SDL device name, empty = system default
    std::string preferredDevice;

    // physical device stream was opened on, 0 = system default
    SDL_AudioDeviceID deviceId = 0;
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
    std::string modId;

    // jitter buffer (fixed ring)
    std::mutex bufMutex;
    std::array<s16, kMaxBufferedSamples> samples{};
    size_t readPos = 0;
    size_t count = 0;
    bool primed = false;

    ~Speaker() {
        // remove the source first so the mixer can start no new callbacks
        if (sourceHandle >= 0) PC_RemovePCMSource(sourceHandle);
        { std::lock_guard<std::mutex> lock(bufMutex); } // wait out an in-flight speakerSource
        if (resamplerReady) ma_resampler_uninit(&resampler, nullptr);
        if (decoder) opus_decoder_destroy(decoder);
    }
};

void speakerSource(void* user, s16* out, int numStereoFrames) {
    auto* sp = static_cast<Speaker*>(user);
    std::lock_guard<std::mutex> lock(sp->bufMutex);

    if (!sp->primed && sp->count >= kPrebufferSamples) sp->primed = true;

    for (int i = 0; i < numStereoFrames; ++i) {
        s16 s = 0;
        if (sp->primed) {
            if (sp->count > 0) {
                s = sp->samples[sp->readPos];
                sp->readPos = (sp->readPos + 1) % kMaxBufferedSamples;
                --sp->count;
            } else {
                sp->primed = false; // underrun
            }
        }
        out[i * 2] = s;
        out[i * 2 + 1] = s;
    }
}

constexpr Uint64 kSpeakerRetryMs = 2000;

struct FailedSpeaker {
    Uint64 retryAtMs;
    std::string modId;
};

std::mutex s_speakersMutex;
std::unordered_map<int, std::unique_ptr<Speaker>> speakers;
std::unordered_map<int, FailedSpeaker> failedSpeakers;

std::unique_ptr<Speaker> createSpeaker(int id) {
    auto sp = std::make_unique<Speaker>();

    int err = 0;
    sp->decoder = opus_decoder_create(kSampleRate, kChannels, &err);
    if (err != OPUS_OK || !sp->decoder) {
        LOG_ERROR("microphone: speaker {}: opus_decoder_create failed: {}", id, opus_strerror(err));
        return nullptr;
    }

    ma_resampler_config cfg = ma_resampler_config_init(
        ma_format_f32, kChannels, kSampleRate, kGameSampleRate, ma_resample_algorithm_linear);
    if (ma_resampler_init(&cfg, nullptr, &sp->resampler) != MA_SUCCESS) {
        LOG_ERROR("microphone: speaker {}: ma_resampler_init failed", id);
        return nullptr;
    }
    sp->resamplerReady = true;

    sp->sourceHandle = PC_AddPCMSource(speakerSource, sp.get());
    if (sp->sourceHandle < 0) {
        LOG_ERROR("microphone: speaker {}: PC_AddPCMSource failed", id);
        return nullptr;
    }
    sp->modId = std::string(activeModId());
    return sp;
}

Speaker* getSpeaker(int id) {
    std::lock_guard<std::mutex> lock(s_speakersMutex);
    auto it = speakers.find(id);
    if (it != speakers.end()) return it->second.get();

    const Uint64 now = SDL_GetTicks();
    auto failed = failedSpeakers.find(id);
    if (failed != failedSpeakers.end() && now < failed->second.retryAtMs) return nullptr;

    std::unique_ptr<Speaker> sp = createSpeaker(id);
    if (!sp) {
        failedSpeakers[id] = { now + kSpeakerRetryMs, std::string(activeModId()) };
        return nullptr;
    }

    failedSpeakers.erase(id);
    Speaker* raw = sp.get();
    speakers[id] = std::move(sp);
    return raw;
}

// must be called with g.mutex held
void encodePending() {
    const float gain = g.inputGain.load(std::memory_order_relaxed);
    const float thresholdDb = g.thresholdDb.load(std::memory_order_relaxed);
    const bool enabled = g.enabled.load(std::memory_order_relaxed);

    while (g.pending.size() >= static_cast<size_t>(kFrameSamples)) {
        float* frame = g.pending.data();

        // apply input gain, then measure the frame's RMS level
        double sumSquares = 0.0;
        for (int i = 0; i < kFrameSamples; ++i) {
            const float v = std::clamp(frame[i] * gain, -1.0f, 1.0f);
            frame[i] = v;
            sumSquares += static_cast<double>(v) * v;
        }

        const float rms = static_cast<float>(std::sqrt(sumSquares / kFrameSamples));
        const float levelDb = rms > 0.0f ? std::max(kSilenceDb, 20.0f * std::log10(rms)) : kSilenceDb;
        g.levelDb.store(levelDb, std::memory_order_relaxed);

        // holds open briefly so word endings don't get clipped
        bool open = enabled && (thresholdDb <= kSilenceDb || levelDb >= thresholdDb);
        if (!enabled) {
            g.gateHoldFrames = 0;
        } else if (open) {
            g.gateHoldFrames = kGateHoldFrames;
        } else if (g.gateHoldFrames > 0) {
            --g.gateHoldFrames;
            open = true;
        }
        g.transmitting.store(open, std::memory_order_relaxed);

        if (open) {
            // if full, drop the oldest to make room
            if (g.ringCount == kMaxQueuedPackets) {
                g.ringHead = (g.ringHead + 1) % kMaxQueuedPackets;
                --g.ringCount;
            }

            PacketSlot& slot = g.ring[(g.ringHead + g.ringCount) % kMaxQueuedPackets];
            const int bytes = opus_encode_float(g.encoder, frame, kFrameSamples,
                                                slot.data, kMaxPacketBytes);
            if (bytes > 0) {
                slot.size = static_cast<uint16_t>(bytes);
                ++g.ringCount;
            } else if (bytes < 0) {
                LOG_ERROR("microphone: opus_encode_float failed: {}", opus_strerror(bytes));
            }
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
    float buffer[kFrameSamples * 2];

    int remaining = additionalAmount;
    while (remaining > 0) {
        const int want = std::min(remaining, static_cast<int>(sizeof(buffer)));
        const int got = SDL_GetAudioStreamData(stream, buffer, want);
        if (got <= 0) break;

        submitSamples(buffer, got / static_cast<int>(sizeof(float)));
        remaining -= got;
    }
}

struct DeviceInfo {
    std::string name;  // raw SDL name. set_device() matches against this name and it gets persisted
    std::string label; // cleaned up for display
};

// clean SDL device names
std::string cleanDeviceName(const char* raw) {
    std::string s = raw ? raw : "";

    // "Realtek(R) Audio" -> "Realtek Audio"
    for (const std::string mark : { "(R)", "(TM)" }) {
        size_t pos;
        while ((pos = s.find(mark)) != std::string::npos) s.erase(pos, mark.size());
    }

    // Windows numbers duplicate devices: "Microphone (2- Logitech G PRO X)" -> "Microphone (Logitech G PRO X)"
    for (size_t open = s.find('('); open != std::string::npos; open = s.find('(', open + 1)) {
        size_t i = open + 1;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;
        if (i == open + 1 || i >= s.size() || s[i] != '-') continue;
        ++i;
        while (i < s.size() && s[i] == ' ') ++i;
        s.erase(open + 1, i - (open + 1));
    }

    // collapse whitespace and drop control characters
    std::string out;
    bool pendingSpace = false;
    for (unsigned char c : s) {
        if (c < 32 || std::isspace(c)) {
            pendingSpace = !out.empty();
            continue;
        }
        if (pendingSpace) {
            out += ' ';
            pendingSpace = false;
        }
        out += static_cast<char>(c);
    }
    return out.empty() ? "Unknown device" : out;
}

std::vector<DeviceInfo> listDevices() {
    std::vector<DeviceInfo> devices;
    if (!SDL_WasInit(SDL_INIT_AUDIO)) return devices;

    int count = 0;
    SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&count);
    if (!ids) {
        LOG_ERROR("microphone: SDL_GetAudioRecordingDevices failed: {}", SDL_GetError());
        return devices;
    }
    for (int i = 0; i < count; ++i) {
        const char* name = SDL_GetAudioDeviceName(ids[i]);
        if (name) devices.push_back({ name, cleanDeviceName(name) });
    }
    SDL_free(ids);
    return devices;
}

// 0 if no recording device has exactly this name
SDL_AudioDeviceID findDevice(const std::string& name) {
    SDL_AudioDeviceID found = 0;
    int count = 0;
    if (SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&count)) {
        for (int i = 0; i < count && !found; ++i) {
            const char* n = SDL_GetAudioDeviceName(ids[i]);
            if (n && name == n) found = ids[i];
        }
        SDL_free(ids);
    }
    return found;
}

// opens and starts a capture stream on the preferred device (system default if unset or missing)
SDL_AudioStream* openCaptureStream() {
    g.deviceId = 0;
    SDL_AudioDeviceID device = SDL_AUDIO_DEVICE_DEFAULT_RECORDING;
    if (!g.preferredDevice.empty()) {
        device = findDevice(g.preferredDevice);
        if (device == 0) {
            LOG_WARN("microphone: input device '{}' not found, using the system default",
                    g.preferredDevice.c_str());
            device = SDL_AUDIO_DEVICE_DEFAULT_RECORDING;
        }
    }

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = kChannels;
    spec.freq = kSampleRate;

    SDL_AudioStream* stream = SDL_OpenAudioDeviceStream(device, &spec, captureCallback, nullptr);
    if (!stream) {
        LOG_ERROR("microphone: SDL_OpenAudioDeviceStream failed: {}", SDL_GetError());
        return nullptr;
    }

    // devices start paused, so resume them
    if (!SDL_ResumeAudioStreamDevice(stream)) {
        LOG_ERROR("microphone: SDL_ResumeAudioStreamDevice failed: {}", SDL_GetError());
        SDL_DestroyAudioStream(stream);
        return nullptr;
    }
    if (device != SDL_AUDIO_DEVICE_DEFAULT_RECORDING) g.deviceId = device;
    return stream;
}

// empty name = system default. before init() this only records the preference.
// returns false if the requested device wouldn't open
bool setDevice(const std::string& name) {
    g.preferredDevice = name;
    if (!g.initialized) return true;

    // destroy the old stream first so the callback can no longer fire
    if (g.stream) {
        SDL_DestroyAudioStream(g.stream);
        g.stream = nullptr;
    }
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        g.pending.clear();
        g.gateHoldFrames = 0;
    }

    g.levelDb.store(kSilenceDb);
    g.transmitting.store(false);

    g.stream = openCaptureStream();
    if (g.stream) return true;

    if (name.empty()) {
        // the default was what we just tried, so there's nothing to fall back to
        LOG_ERROR("microphone: could not open the system default input device, "
                "no mic input until a working device is set");
        return false;
    }

    LOG_WARN("microphone: could not open input device '%s', falling back to the system default",
            name.c_str());
    g.preferredDevice.clear();
    g.stream = openCaptureStream();
    if (!g.stream) {
        LOG_ERROR("microphone: system default input device also failed to open, "
                "mic input is unavailable (playback is unaffected)");
    }
    return false;
}

DeviceInfo currentDevice() {
    if (g.preferredDevice.empty()) return { "", "System Default" };
    return { g.preferredDevice, cleanDeviceName(g.preferredDevice.c_str()) };
}

void setInputVolume(float v) {
    if (std::isfinite(v)) g.inputGain.store(std::clamp(v, 0.0f, kMaxInputGain));
}

void setThreshold(float db) {
    if (std::isfinite(db)) g.thresholdDb.store(std::clamp(db, kSilenceDb, 0.0f));
}

void stopCapture() {
    // destroy the stream first so the callback can no longer fire
    if (g.stream) {
        SDL_DestroyAudioStream(g.stream);
        g.stream = nullptr;
    }

    {
        std::lock_guard<std::mutex> lock(g.mutex);
        if (g.encoder) {
            opus_encoder_destroy(g.encoder);
            g.encoder = nullptr;
        }
        g.pending.clear();
        g.ringHead = 0;
        g.ringCount = 0;
        g.gateHoldFrames = 0;
    }
    g.deviceId = 0;
    g.levelDb.store(kSilenceDb);
    g.transmitting.store(false);

    g.initialized = false;
}

} // namespace

void handleEvent(const SDL_Event* e) {
    if (!e || e->type != SDL_EVENT_AUDIO_DEVICE_REMOVED) return;
    if (!g.initialized || !g.stream || g.deviceId == 0) return;
    if (!e->adevice.recording || e->adevice.which != g.deviceId) return;

    LOG_WARN("microphone: input device '%s' was removed, falling back to the system default",
            g.preferredDevice.c_str());
    setDevice("");
}


bool init() {
    if (g.initialized) return true;

    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        // TODO: we probably shouldn't init here, but I don't know how else to fix the issue of mods initting before the audio subsystem
        // I think it's safe to assume that something else will tear down the audio subsystem later, so we won't track and close the subsystem ourselves in this file
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            LOG_ERROR("microphone: SDL_InitSubSystem(AUDIO) failed: {}", SDL_GetError());
            return false;
        }
    }

    int opusErr = 0;
    g.encoder = opus_encoder_create(kSampleRate, kChannels, OPUS_APPLICATION_VOIP, &opusErr);
    if (opusErr != OPUS_OK || !g.encoder) {
        LOG_ERROR("microphone: opus_encoder_create failed: {}", opus_strerror(opusErr));
        g.encoder = nullptr;
        stopCapture();
        return false;
    }
    opus_encoder_ctl(g.encoder, OPUS_SET_BITRATE(kBitrate));
    opus_encoder_ctl(g.encoder, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));

    g.pending.reserve(kFrameSamples * 2);

    g.stream = openCaptureStream();
    if (!g.stream) {
        stopCapture();
        return false;
    }

    g.initialized = true;
    return true;
}

void shutdown() {
    stopCapture();

    std::unordered_map<int, std::unique_ptr<Speaker>> doomed;
    {
        std::lock_guard<std::mutex> lock(s_speakersMutex);
        doomed.swap(speakers);
        failedSpeakers.clear();
    }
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
        if (decoded < 0) LOG_ERROR("microphone: opus_decode_float failed: {}", opus_strerror(decoded));
        return -1;
    }

    // 48 kHz -> 32 kHz
    ma_uint64 inFrames = static_cast<ma_uint64>(decoded);
    ma_uint64 outFrames = 0;
    if (ma_resampler_get_expected_output_frame_count(&sp->resampler, inFrames, &outFrames) != MA_SUCCESS ||
        outFrames == 0) {
        return -1;
    }

    constexpr size_t kMaxOutFrames = static_cast<size_t>(kMaxDecodeSamples * kGameSampleRate / kSampleRate + 128);
    float pcm32[kMaxOutFrames];
    ma_uint64 inUsed = inFrames;
    if (outFrames > kMaxOutFrames ||
        ma_resampler_process_pcm_frames(&sp->resampler, pcm48, &inUsed, pcm32, &outFrames) != MA_SUCCESS ||
        outFrames == 0) {
        return -1;
    }

    // float -> s16, appended to the jitter buffer
    {
        std::lock_guard<std::mutex> lock(sp->bufMutex);
        for (ma_uint64 i = 0; i < outFrames; ++i) {
            const float v = std::clamp(pcm32[i], -1.0f, 1.0f);

            if (sp->count == kMaxBufferedSamples) { // if full, drop the oldest to make room
                sp->readPos = (sp->readPos + 1) % kMaxBufferedSamples;
                --sp->count;
            }
            sp->samples[(sp->readPos + sp->count) % kMaxBufferedSamples] =
                static_cast<s16>(std::lrintf(v * 32767.0f));
            ++sp->count;
        }
    }

    if (std::isfinite(volume) && volume != sp->volume) {
        PC_SetPCMSourceVolume(sp->sourceHandle, volume);
        sp->volume = volume;
    }

    return sp->sourceHandle;
}

void releaseSpeaker(int speakerId) {
    std::unique_ptr<Speaker> doomed;
    {
        std::lock_guard<std::mutex> lock(s_speakersMutex);
        auto it = speakers.find(speakerId);
        if (it != speakers.end()) {
            doomed = std::move(it->second);
            speakers.erase(it);
        }
        failedSpeakers.erase(speakerId);
    }
}

void releaseMod(std::string_view modId) {
    if (modId.empty()) return;

    std::vector<std::unique_ptr<Speaker>> doomed;
    {
        std::lock_guard<std::mutex> lock(s_speakersMutex);
        for (auto it = speakers.begin(); it != speakers.end();) {
            if (it->second && it->second->modId == modId) {
                doomed.push_back(std::move(it->second));
                it = speakers.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = failedSpeakers.begin(); it != failedSpeakers.end();) {
            if (it->second.modId == modId) it = failedSpeakers.erase(it);
            else ++it;
        }
    }
}

std::vector<uint8_t> getNextPacket() {
    std::lock_guard<std::mutex> lock(g.mutex);
    if (g.ringCount == 0) return {};

    const PacketSlot& slot = g.ring[g.ringHead];
    std::vector<uint8_t> packet(slot.data, slot.data + slot.size);
    g.ringHead = (g.ringHead + 1) % kMaxQueuedPackets;
    --g.ringCount;
    return packet;
}

} // namespace cr::mod::api::microphone

namespace cr::mod::api {

MicrophoneManager &MicrophoneManager::instance() {
    static MicrophoneManager s_instance;
    return s_instance;
}

bool MicrophoneManager::init() {
    return microphone::init();
}

void MicrophoneManager::shutdown() {
    microphone::shutdown();
}

std::vector<uint8_t> MicrophoneManager::getNextPacket() {
    return microphone::getNextPacket();
}

int MicrophoneManager::playPacket(int speakerId, const uint8_t* data, int size, float volume) {
    return microphone::playPacket(speakerId, data, size, volume);
}

void MicrophoneManager::releaseSpeaker(int speakerId) {
    microphone::releaseSpeaker(speakerId);
}

void MicrophoneManager::releaseMod(std::string_view modId) {
    microphone::releaseMod(modId);
}

void MicrophoneManager::handleEvent(const SDL_Event* e) {
    microphone::handleEvent(e);
}

int openCourageMicrophone(lua_State *L) {
    sol::state_view lua(L);
    sol::table mic = lua.create_table();

    mic["init"] = []() -> bool {
        return microphone::init();
    };

    mic["shutdown"] = []() {
        microphone::stopCapture();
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

    mic["get_devices"] = [](sol::this_state s) -> sol::table {
        sol::state_view lua(s);
        sol::table list = lua.create_table();
        const std::string& selected = microphone::g.preferredDevice;

        sol::table def = lua.create_table();
        def["name"] = "";
        def["label"] = "System Default";
        def["is_selected"] = selected.empty();
        list[1] = def;

        int index = 2;
        for (const auto& d : microphone::listDevices()) {
            sol::table entry = lua.create_table();
            entry["name"] = d.name;
            entry["label"] = d.label;
            entry["is_selected"] = (d.name == selected);
            list[index++] = entry;
        }
        return list;
    };

    // current device as { name, label }
    mic["get_device"] = [](sol::this_state s) -> sol::table {
        sol::state_view lua(s);
        const microphone::DeviceInfo d = microphone::currentDevice();
        sol::table t = lua.create_table();
        t["name"] = d.name;
        t["label"] = d.label;
        return t;
    };

    // nil or "" = system default. safe to call before init(). false = couldn't open it, fell back to default
    mic["set_device"] = [](sol::optional<std::string> name) -> bool {
        return microphone::setDevice(name.value_or(""));
    };

    // linear gain on mic, 0..4 (1 = unchanged)
    mic["set_input_volume"] = [](float v) { microphone::setInputVolume(v); };
    mic["get_input_volume"] = []() -> float { return microphone::g.inputGain.load(); };

    // noise gate in dBFS, -90..0. at or below -90 the gate is off
    mic["set_threshold"] = [](float db) { microphone::setThreshold(db); };
    mic["get_threshold"] = []() -> float { return microphone::g.thresholdDb.load(); };

    // level of mic in dBFS (-90..0, after input volume, before the gate) and whether the gate is open
    mic["get_level"] = []() -> float { return microphone::g.levelDb.load(); };
    mic["is_transmitting"] = []() -> bool { return microphone::g.transmitting.load(); };

    mic["set_enabled"] = [](bool v) { microphone::g.enabled.store(v); };
    mic["get_enabled"] = []() -> bool { return microphone::g.enabled.load(); };

    sol::stack::push(L, mic);
    return 1;
}

} // namespace cr::mod::api
