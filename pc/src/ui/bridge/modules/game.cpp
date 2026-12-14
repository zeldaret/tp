#include "cr/ui/bridge/module.hpp"

#include "cr/ui/overlay.hpp"
#include "cr/ui/saves.hpp"
#include "cr/ui/session.hpp"
#include "cr/ui/themes/runtime.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "d/d_com_inf_game.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"
#include "m_Do/m_Do_Reset.h"

namespace cr::ui::bridge {
    namespace {
        constexpr float kRespawnEventTimeoutSeconds = 8.0f;

        class Game final : public Module {
        public:
            Game() {
                on("game/start", &Game::start);
                on("game/resume", &Game::resume);
                on("game/title", &Game::title);
                on("game/respawn", &Game::respawn);
                on("game/exit", &Game::exit);
                on("ui/fatal-error", &Game::uiCrashed);
            }

            void tick(float dt) override {
                tickRespawn(dt);
                saves::tickPendingLoad();
            }

        private:
            struct Respawn {
                bool active = false;
                std::string stage;
                short point = 0;
                signed char room = 0;
                signed char layer = 0;
                float waitedSeconds = 0.0f;
            };

            static saves::FreshNames freshNames(const Json &message) {
                return {.player = message.value("playerName", ""), .horse = message.value("horseName", "")};
            }

            void start(const Json &message) {
                const std::string mode = message.value("mode", "new");
                LOG_INFO("game/start: mode {}, file \"{}\", slot {}", mode, message.value("file", ""), message.value("slot", -1));
                if (phase() != Phase::Boot) {
                    LOG_WARN("game/start ignored, a game is already running");
                    return;
                }

                bool started = true;
                if (mode == "continue") {
                    saves::requestContinue();
                } else if (mode == "load") {
                    started = saves::requestLoad(message.value("file", ""), message.value("slot", -1));
                } else if (mode == "fresh") {
                    const std::string file = message.value("file", "");
                    const saves::FreshNames names = freshNames(message);
                    started = file.empty() ? saves::requestNew(names) : saves::requestNewInSlot(file, message.value("slot", -1), names);
                } else if (mode == "freshFile") {
                    started = saves::requestNewCard(freshNames(message), message.value("fileName", ""));
                } else {
                    saves::cancelPendingLoad();
                }

                if (!started) {
                    emit({{"type", "game/start-failed"}, {"message", saves::lastError()}});
                    return;
                }

                enterGame();
                overlay().closeMenu();
            }

            static void resume(const Json &) {
                if (phase() == Phase::Game)
                    overlay().closeMenu();
            }

            static void title(const Json &) {
                if (phase() != Phase::Game)
                    return;
                if (!fpcM_SearchByName(fpcNm_LOGO_SCENE_e))
                    mDoRst_resetCallBack(-1, nullptr);
                saves::cancelPendingLoad();
                saves::rescan();
                leaveGame();
                overlay().openMenu("/main");
            }

            void respawn(const Json &) {
                if (phase() != Phase::Game || !fpcM_SearchByName(fpcNm_PLAY_SCENE_e) || !dComIfGp_getPlayer(0))
                    return;

                const char *stage = dComIfGp_getStartStageName();
                if (!stage || !stage[0]) {
                    LOG_WARN("game/respawn: no start stage recorded");
                    return;
                }

                respawn_ = {
                    .active = true,
                    .stage = stage,
                    .point = dComIfGp_getStartStagePoint(),
                    .room = dComIfGp_getStartStageRoomNo(),
                    .layer = dComIfGp_getStartStageLayer(),
                };
                if (dComIfGp_event_runCheck())
                    dComIfGp_event_reset();
                overlay().closeMenu();
            }

            static void exit(const Json &) {
                requestExit();
            }

            static void uiCrashed(const Json &message) {
                const std::string reason = message.value("message", "");
                LOG_ERROR("creact UI crashed: {} {}", reason, message.value("componentStack", ""));
                if (themes::recoverFromCrash(reason))
                    return;
                if (phase() == Phase::Boot)
                    enterGame();
                overlay().closeMenu();
            }

            void tickRespawn(float dt) {
                if (!respawn_.active || phase() != Phase::Game)
                    return;
                if (mDoRst::isReset()) {
                    respawn_ = {};
                    return;
                }

                respawn_.waitedSeconds += dt;
                if (dComIfGp_event_runCheck() && respawn_.waitedSeconds < kRespawnEventTimeoutSeconds)
                    return;

                const Respawn target = respawn_;
                respawn_ = {};
                dComIfGp_setNextStage(target.stage.c_str(), target.point, target.room, target.layer);
            }

            Respawn respawn_;
        };

        CR_BRIDGE_MODULE(Game)
    } // namespace
} // namespace cr::ui::bridge
