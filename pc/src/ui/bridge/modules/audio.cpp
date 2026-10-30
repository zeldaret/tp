#include "cr/ui/bridge/module.hpp"

#include "cr/ui/overlay.hpp"
#include "cr/ui/ui_audio.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <map>

namespace cr::ui::bridge {
    namespace {
        const std::map<std::string, std::string, std::less<>> kTracks = {
            {"splash", "music/rainfallSplash.ogg"},
        };

        class Audio final : public Module {
        public:
            Audio() {
                on("audio/play", &Audio::play);
                on("audio/stop", &Audio::stop);
            }

        private:
            static void play(const Json &message) {
                const std::string name = message.value("track", "");
                const auto track = kTracks.find(name);
                if (track == kTracks.end()) {
                    LOG_WARN("audio/play: unknown track {}", name);
                    return;
                }
                playTrack(overlay().assetsRoot() / track->second);
            }

            static void stop(const Json &) {
                stopTrack();
            }
        };

        CR_BRIDGE_MODULE(Audio)
    } // namespace
} // namespace cr::ui::bridge
