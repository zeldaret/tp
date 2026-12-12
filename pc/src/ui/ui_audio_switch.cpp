#include "cr/ui/ui_audio.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include <stb_vorbis.c>

namespace cr::ui {
    namespace {
        constexpr int kMixRate = 32000;
        constexpr float kSampleMin = -32768.0f;
        constexpr float kSampleMax = 32767.0f;

        struct Pcm {
            std::unique_ptr<short, decltype(&std::free)> samples{nullptr, &std::free};
            int frames = 0;
            int channels = 0;
            int rate = 0;
        };

        Pcm decode(const std::string &path) {
            Pcm pcm;
            short *samples = nullptr;
            const int frames = stb_vorbis_decode_filename(path.c_str(), &pcm.channels, &pcm.rate, &samples);
            pcm.samples.reset(samples);
            if (frames <= 0 || !samples || pcm.channels <= 0 || pcm.rate <= 0) {
                LOG_WARN("ui audio: could not decode {}", path);
                return pcm;
            }

            pcm.frames = frames;
            return pcm;
        }

        short mixedSample(short current, float added) {
            return static_cast<short>(std::clamp(static_cast<float>(current) + added, kSampleMin, kSampleMax));
        }

        class Voice {
        public:
            void start(Pcm pcm, float gain, bool loop, float startSeconds) {
                pcm_ = std::move(pcm);
                gain_ = gain;
                loop_ = loop;
                step_ = static_cast<double>(pcm_.rate) / kMixRate;
                position_ = std::min(static_cast<double>(pcm_.frames), static_cast<double>(startSeconds) * pcm_.rate);
                playing_ = pcm_.frames > 0;
            }

            void restart() {
                position_ = 0.0;
                playing_ = pcm_.frames > 0;
            }

            void fadeOut(float seconds) {
                if (fadeStep_ > 0.0f)
                    return;
                fadeStep_ = 1.0f / (seconds * kMixRate);
            }

            bool playing() const {
                return playing_;
            }

            void mix(short *stereo, int frameCount) {
                for (int frame = 0; frame < frameCount && playing_; ++frame) {
                    if (position_ >= pcm_.frames) {
                        if (!loop_) {
                            playing_ = false;
                            break;
                        }
                        position_ -= pcm_.frames;
                    }

                    const int index = static_cast<int>(position_);
                    const int next = index + 1 < pcm_.frames ? index + 1 : (loop_ ? 0 : index);
                    const float blend = static_cast<float>(position_ - index);
                    const float volume = gain_ * fadeGain_;
                    const int rightChannel = pcm_.channels > 1 ? 1 : 0;

                    stereo[frame * 2] = mixedSample(stereo[frame * 2], sampleAt(index, next, 0, blend) * volume);
                    stereo[frame * 2 + 1] = mixedSample(stereo[frame * 2 + 1], sampleAt(index, next, rightChannel, blend) * volume);

                    position_ += step_;
                    fadeGain_ -= fadeStep_;
                    if (fadeGain_ <= 0.0f)
                        playing_ = false;
                }
            }

        private:
            float sampleAt(int index, int next, int channel, float blend) const {
                const short *samples = pcm_.samples.get();
                const float current = samples[index * pcm_.channels + channel];
                const float following = samples[next * pcm_.channels + channel];
                return current + (following - current) * blend;
            }

            Pcm pcm_;
            float gain_ = 1.0f;
            bool loop_ = false;
            double step_ = 1.0;
            double position_ = 0.0;
            float fadeGain_ = 1.0f;
            float fadeStep_ = 0.0f;
            bool playing_ = false;
        };

        class Track {
        public:
            Track(const std::filesystem::path &path, float gain, bool loop, float startSeconds)
                : gain_(gain), loop_(loop), startSeconds_(startSeconds), decoding_(std::async(std::launch::async, decode, path.string())) {}

            Track(const Track &) = delete;

            Track &operator=(const Track &) = delete;

            void fadeOut(float seconds) {
                voice_.fadeOut(seconds);
            }

            bool update() {
                if (!decoding_.valid())
                    return voice_.playing();
                if (decoding_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
                    return true;

                voice_.start(decoding_.get(), gain_, loop_, startSeconds_);
                return voice_.playing();
            }

            void mix(short *stereo, int frameCount) {
                voice_.mix(stereo, frameCount);
            }

        private:
            float gain_;
            bool loop_;
            float startSeconds_;
            std::future<Pcm> decoding_;
            Voice voice_;
        };

        std::mutex sMixMutex;
        std::map<std::string, Track, std::less<>> sTracks;
        std::map<std::string, Voice, std::less<>> sSounds;

        void mixVoices(short *stereo, int frameCount) {
            const std::unique_lock<std::mutex> lock(sMixMutex, std::try_to_lock);
            if (!lock.owns_lock())
                return;

            for (auto &track: sTracks)
                track.second.mix(stereo, frameCount);
            for (auto &sound: sSounds)
                sound.second.mix(stereo, frameCount);
        }
    } // namespace

    void playTrack(std::string_view name, const std::filesystem::path &oggPath, float gain, bool loop, float startSeconds) {
        const std::lock_guard<std::mutex> lock(sMixMutex);
        if (const auto playing = sTracks.find(name); playing != sTracks.end())
            sTracks.erase(playing);
        sTracks.try_emplace(std::string(name), oggPath, gain, loop, startSeconds);
    }

    void stopTrack(std::string_view name, float fadeSeconds) {
        const std::lock_guard<std::mutex> lock(sMixMutex);
        const auto track = sTracks.find(name);
        if (track == sTracks.end())
            return;

        if (fadeSeconds > 0.0f)
            track->second.fadeOut(fadeSeconds);
        else
            sTracks.erase(track);
    }

    void stopTracks(float fadeSeconds) {
        const std::lock_guard<std::mutex> lock(sMixMutex);
        if (fadeSeconds <= 0.0f) {
            sTracks.clear();
            return;
        }

        for (auto &track: sTracks)
            track.second.fadeOut(fadeSeconds);
    }

    void playSound(const std::filesystem::path &oggPath, float gain) {
        const std::string name = oggPath.string();
        {
            const std::lock_guard<std::mutex> lock(sMixMutex);
            if (const auto sound = sSounds.find(name); sound != sSounds.end()) {
                sound->second.restart();
                return;
            }
        }

        Pcm pcm = decode(name);
        const std::lock_guard<std::mutex> lock(sMixMutex);
        sSounds[name].start(std::move(pcm), gain, false, 0.0f);
    }

    void tickAudio(float) {
        const std::lock_guard<std::mutex> lock(sMixMutex);
        std::erase_if(sTracks, [](auto &track) { return !track.second.update(); });
    }
} // namespace cr::ui

extern "C" void NXAuxAudio_Mix(short *stereoInterleaved, int frameCount) {
    cr::ui::mixVoices(stereoInterleaved, frameCount);
}
