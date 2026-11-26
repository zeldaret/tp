#include "cr/ui/ui_audio.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <future>
#include <map>
#include <memory>
#include <string>

#include <stb_vorbis.c>

namespace cr::ui {
    namespace {
        constexpr float kBufferSeconds = 2.0f;

        struct Pcm {
            std::unique_ptr<short, decltype(&std::free)> samples{nullptr, &std::free};
            int bytes = 0;
            SDL_AudioSpec spec{};
        };

        Pcm decode(const std::string &path) {
            Pcm pcm;
            int channels = 0;
            int rate = 0;
            short *samples = nullptr;
            const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &rate, &samples);
            pcm.samples.reset(samples);
            if (frames <= 0 || !samples) {
                LOG_WARN("ui audio: could not decode {}", path);
                return pcm;
            }

            pcm.bytes = frames * channels * static_cast<int>(sizeof(short));
            pcm.spec = {.format = SDL_AUDIO_S16, .channels = channels, .freq = rate};
            return pcm;
        }

        bool audioReady() {
            static const bool ready = [] {
                if (SDL_InitSubSystem(SDL_INIT_AUDIO))
                    return true;
                LOG_WARN("ui audio: SDL audio unavailable: {}", SDL_GetError());
                return false;
            }();
            return ready;
        }

        SDL_AudioStream *openStream(const Pcm &pcm, float gain) {
            if (pcm.bytes <= 0 || !audioReady())
                return nullptr;

            SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &pcm.spec, nullptr, nullptr);
            if (!stream) {
                LOG_WARN("ui audio: could not open a playback stream: {}", SDL_GetError());
                return nullptr;
            }

            SDL_SetAudioStreamGain(stream, gain);
            SDL_ResumeAudioStreamDevice(stream);
            return stream;
        }

        void closeStream(SDL_AudioStream *stream) {
            if (stream && SDL_WasInit(SDL_INIT_AUDIO))
                SDL_DestroyAudioStream(stream);
        }

        class Track {
        public:
            Track(const std::filesystem::path &path, float gain, bool loop, float startSeconds)
                : gain_(gain), loop_(loop), startSeconds_(startSeconds), decoding_(std::async(std::launch::async, decode, path.string())) {}

            Track(const Track &) = delete;

            Track &operator=(const Track &) = delete;

            ~Track() {
                closeStream(stream_);
            }

            void fadeOut(float seconds) {
                if (fadeLength_ > 0.0f)
                    return;
                fadeLength_ = seconds;
                fadeLeft_ = seconds;
            }

            bool update(float dt) {
                if (decoding_.valid()) {
                    if (decoding_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
                        return true;
                    pcm_ = decoding_.get();
                    cursor_ = std::min(pcm_.bytes, static_cast<int>(startSeconds_ * pcm_.spec.freq) * pcm_.spec.channels * static_cast<int>(sizeof(short)));
                    stream_ = openStream(pcm_, gain_);
                }

                if (!stream_)
                    return false;

                feed();
                return fade(dt) && !finished();
            }

        private:
            void feed() {
                const int buffered = static_cast<int>(kBufferSeconds * pcm_.spec.freq) * pcm_.spec.channels * static_cast<int>(sizeof(short));
                const auto *data = reinterpret_cast<const Uint8 *>(pcm_.samples.get());
                while (cursor_ < pcm_.bytes && SDL_GetAudioStreamQueued(stream_) < buffered) {
                    const int chunk = std::min(buffered, pcm_.bytes - cursor_);
                    SDL_PutAudioStreamData(stream_, data + cursor_, chunk);
                    cursor_ += chunk;
                    if (cursor_ < pcm_.bytes)
                        continue;
                    if (loop_)
                        cursor_ = 0;
                    else
                        SDL_FlushAudioStream(stream_);
                }
            }

            bool fade(float dt) {
                if (fadeLength_ <= 0.0f)
                    return true;
                fadeLeft_ -= dt;
                if (fadeLeft_ <= 0.0f)
                    return false;
                SDL_SetAudioStreamGain(stream_, gain_ * fadeLeft_ / fadeLength_);
                return true;
            }

            bool finished() const {
                return !loop_ && cursor_ >= pcm_.bytes && SDL_GetAudioStreamAvailable(stream_) == 0;
            }

            float gain_;
            bool loop_;
            float startSeconds_;
            std::future<Pcm> decoding_;
            Pcm pcm_;
            SDL_AudioStream *stream_ = nullptr;
            int cursor_ = 0;
            float fadeLeft_ = 0.0f;
            float fadeLength_ = 0.0f;
        };

        class Sound {
        public:
            Sound(const std::filesystem::path &path, float gain) : pcm_(decode(path.string())), stream_(openStream(pcm_, gain)) {}

            Sound(const Sound &) = delete;

            Sound &operator=(const Sound &) = delete;

            ~Sound() {
                closeStream(stream_);
            }

            void play() {
                if (!stream_)
                    return;
                SDL_ClearAudioStream(stream_);
                SDL_PutAudioStreamData(stream_, pcm_.samples.get(), pcm_.bytes);
                SDL_FlushAudioStream(stream_);
            }

        private:
            Pcm pcm_;
            SDL_AudioStream *stream_;
        };

        std::map<std::string, Track, std::less<>> sTracks;
        std::map<std::string, Sound, std::less<>> sSounds;
    } // namespace

    void playTrack(std::string_view name, const std::filesystem::path &oggPath, float gain, bool loop, float startSeconds) {
        if (const auto playing = sTracks.find(name); playing != sTracks.end())
            sTracks.erase(playing);
        sTracks.try_emplace(std::string(name), oggPath, gain, loop, startSeconds);
    }

    void stopTrack(std::string_view name, float fadeSeconds) {
        const auto track = sTracks.find(name);
        if (track == sTracks.end())
            return;

        if (fadeSeconds > 0.0f)
            track->second.fadeOut(fadeSeconds);
        else
            sTracks.erase(track);
    }

    void stopTracks(float fadeSeconds) {
        if (fadeSeconds <= 0.0f) {
            sTracks.clear();
            return;
        }

        for (auto &track: sTracks)
            track.second.fadeOut(fadeSeconds);
    }

    void playSound(const std::filesystem::path &oggPath, float gain) {
        sSounds.try_emplace(oggPath.string(), oggPath, gain).first->second.play();
    }

    void tickAudio(float dt) {
        std::erase_if(sTracks, [dt](auto &track) { return !track.second.update(dt); });
    }
} // namespace cr::ui
