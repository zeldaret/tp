#include "cr/ui/bridge/module.hpp"

#include "cr/ui/overlay.hpp"
#include "cr/ui/ui_audio.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <map>

namespace cr::ui::bridge {
    namespace {
        constexpr float kSoundGain = 0.7f;

        struct Track {
            const char *file;
            float gain;
            bool loop;
        };

        const std::map<std::string, Track, std::less<>> kTracks = {
            {"splash", {"music/rainfallSplash.ogg", 0.8f, false}},
            {"menu", {"music/mainMenu.ogg", 0.6f, true}},
            {"rain", {"music/rainAndFire.ogg", 0.5f, true}},
            {"bells", {"music/bells.ogg", 0.5f, true}},
        };

        const std::map<std::string, std::string, std::less<>> kSounds = {
            {"hover", "sfx/hover.ogg"},
            {"click", "sfx/click.ogg"},
            {"start", "sfx/startGame.ogg"},
        };

        class Audio final : public Module {
        public:
            Audio() {
                on("audio/play", &Audio::play);
                on("audio/stop", &Audio::stop);
                on("audio/sound", &Audio::sound);
            }

            void tick(float dt) override {
                tickAudio(dt);
            }

        private:
            static void play(const Json &message) {
                const std::string name = message.value("track", "");
                const auto track = kTracks.find(name);
                if (track == kTracks.end()) {
                    LOG_WARN("audio/play: unknown track {}", name);
                    return;
                }
                const float startSeconds = message.value("startMs", 0.0f) / 1000.0f;
                playTrack(name, overlay().assetsRoot() / track->second.file, track->second.gain, track->second.loop, startSeconds);
            }

            static void stop(const Json &message) {
                const float fadeSeconds = message.value("fadeMs", 0.0f) / 1000.0f;
                if (message.contains("track"))
                    stopTrack(message.value("track", ""), fadeSeconds);
                else
                    stopTracks(fadeSeconds);
            }

            static void sound(const Json &message) {
                const std::string name = message.value("sound", "");
                const auto file = kSounds.find(name);
                if (file == kSounds.end()) {
                    LOG_WARN("audio/sound: unknown sound {}", name);
                    return;
                }
                playSound(overlay().assetsRoot() / file->second, kSoundGain);
            }
        };

        CR_BRIDGE_MODULE(Audio)
    } // namespace
} // namespace cr::ui::bridge
