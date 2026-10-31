#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/session.hpp"

namespace cr::ui::bridge {
    namespace {
        const char *regionName() {
#if VERSION == VERSION_GCN_PAL
            return "PAL";
#elif VERSION == VERSION_GCN_JPN
            return "NTSC-J";
#else
            return "NTSC-U";
#endif
        }

        class SessionValues final : public Module {
        public:
            SessionValues() {
                answer("boot/state", &SessionValues::bootState);
                answer("game/state", &SessionValues::gameState);
            }

        private:
            static Json bootState(const Json &) {
                return {
                    {"phase", phase() == Phase::Boot ? "menu" : "game"},
                    {"version", APP_VERSION},
                    {"assetsReady", true},
                    {"defaultIsoPath", nullptr},
                    {"playStyleChosen", Config::game.play_style_chosen.value},
                };
            }

            static Json gameState(const Json &) {
                return {
                    {"scene", phase() == Phase::Boot ? "boot" : "field"},
                    {"paused", phase() == Phase::Game && overlay().visible()},
                    {"fps", 30},
                    {"region", regionName()},
                    {"buildHash", APP_VERSION},
                };
            }
        };

        CR_BRIDGE_MODULE(SessionValues)
    } // namespace
} // namespace cr::ui::bridge
