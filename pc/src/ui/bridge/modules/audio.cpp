#include "cr/ui/bridge/module.hpp"

#include "cr/ui/overlay.hpp"
#include "cr/ui/themes/runtime.hpp"
#include "cr/ui/ui_audio.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <string>

namespace cr::ui::bridge {
    namespace {
        const themes::AudioFile *findIn(const themes::AudioTable &table, std::string_view name) {
            const auto found = table.find(name);
            return found == table.end() ? nullptr : &found->second;
        }

        const themes::AudioFile *findTrack(std::string_view name) {
            const themes::Theme *theme = themes::active();
            return theme ? findIn(theme->tracks, name) : nullptr;
        }

        const themes::AudioFile *findSound(std::string_view name) {
            const themes::Theme *theme = themes::active();
            return theme ? findIn(theme->sounds, name) : nullptr;
        }

        std::filesystem::path themeFile(const std::string &file) {
            return overlay().assetsRoot() / std::filesystem::path(std::u8string(file.begin(), file.end()));
        }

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
                const themes::AudioFile *track = findTrack(name);
                if (!track) {
                    LOG_WARN("audio/play: unknown track {}", name);
                    return;
                }
                const float startSeconds = message.value("startMs", 0.0f) / 1000.0f;
                playTrack(name, themeFile(track->file), track->gain, track->loop, startSeconds);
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
                const themes::AudioFile *sound = findSound(name);
                if (!sound) {
                    LOG_WARN("audio/sound: unknown sound {}", name);
                    return;
                }
                playSound(themeFile(sound->file), sound->gain);
            }
        };

        CR_BRIDGE_MODULE(Audio)
    } // namespace
} // namespace cr::ui::bridge
