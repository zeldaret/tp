#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/session.hpp"

#include "d/d_com_inf_game.h"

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

        const char *phaseName() {
            switch (phase()) {
                case Phase::Boot:
                    return "menu";
                case Phase::Crash:
                    return "crash";
                default:
                    return "game";
            }
        }

        long long ticksToMinutes(OSTime ticks) {
            return ticks > 0 ? ticks / (static_cast<OSTime>(OS_TIMER_CLOCK) * 60) : 0;
        }

        class SessionValues final : public Module {
        public:
            SessionValues() {
                answer("boot/state", &SessionValues::bootState);
                answer("game/state", &SessionValues::gameState);
                answer("game/playtime", &SessionValues::playTime);
            }

        private:
            static Json bootState(const Json &) {
                return {
                    {"phase", phaseName()},
                    {"version", APP_VERSION},
                    {"assetsReady", true},
                    {"defaultIsoPath", nullptr},
                    {"playStyleChosen", Config::game.play_style_chosen.value},
                };
            }

            static Json gameState(const Json &) {
                return {
                    {"scene", phase() == Phase::Game ? "field" : "boot"},
                    {"paused", phase() == Phase::Game && overlay().visible()},
                    {"fps", 30},
                    {"region", regionName()},
                    {"buildHash", APP_VERSION},
                };
            }

            Json playTime(const Json &) {
                const OSTime saveStart = dComIfGs_getSaveStartTime();
                if (phase() != Phase::Game || saveStart <= 0)
                    return nullptr;

                const OSTime now = OSGetTime();
                return {
                    {"sessionMinutes", ticksToMinutes(now - launchTime_)},
                    {"playedMinutes", ticksToMinutes(now - saveStart + dComIfGs_getSaveTotalTime())},
                };
            }

            OSTime launchTime_ = OSGetTime();
        };

        CR_BRIDGE_MODULE(SessionValues)
    } // namespace
} // namespace cr::ui::bridge
