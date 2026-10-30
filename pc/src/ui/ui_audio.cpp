#include "cr/ui/ui_audio.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <SDL3/SDL.h>

#include <cstdlib>
#include <memory>
#include <string>

#include <stb_vorbis.c>

namespace cr::ui {
    namespace {
        constexpr float kTrackGain = 0.8f;

        using Pcm = std::unique_ptr<short, decltype(&std::free)>;

        SDL_AudioStream *sStream = nullptr;
    } // namespace

    void playTrack(const std::filesystem::path &oggPath) {
        stopTrack();

        const std::string path = oggPath.string();
        int channels = 0;
        int rate = 0;
        short *decoded = nullptr;
        const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &rate, &decoded);
        const Pcm pcm(decoded, &std::free);
        if (frames <= 0 || !pcm) {
            LOG_WARN("ui audio: could not decode {}", path);
            return;
        }

        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            LOG_WARN("ui audio: SDL audio unavailable: {}", SDL_GetError());
            return;
        }

        const SDL_AudioSpec spec = {.format = SDL_AUDIO_S16, .channels = channels, .freq = rate};
        sStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!sStream) {
            LOG_WARN("ui audio: could not open a playback stream: {}", SDL_GetError());
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            return;
        }

        SDL_PutAudioStreamData(sStream, pcm.get(), frames * channels * static_cast<int>(sizeof(short)));
        SDL_FlushAudioStream(sStream);
        SDL_SetAudioStreamGain(sStream, kTrackGain);
        SDL_ResumeAudioStreamDevice(sStream);
    }

    void stopTrack() {
        if (!sStream)
            return;

        SDL_DestroyAudioStream(sStream);
        sStream = nullptr;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
} // namespace cr::ui
