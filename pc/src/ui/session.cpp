#include "cr/ui/session.hpp"
#include "cr/ui/overlay.hpp"

#include "dolphin/ai.h"

namespace cr::ui {
    namespace {
        Phase sPhase = Phase::Boot;
        bool sExitRequested = false;
        bool sAudioHeld = false;
    } // namespace

    Phase phase() {
        return sPhase;
    }

    void showCrash() {
        sPhase = Phase::Crash;
    }

    void hideCrash() {
        sPhase = Phase::Boot;
    }

    void enterGame() {
        if (sPhase != Phase::Game) {
            sPhase = Phase::Game;
            overlay().pushEvent(R"({"type":"game/phase","phase":"game"})");
        }
        if (sAudioHeld) {
            sAudioHeld = false;
            AIStartDMA();
        }
    }

    void leaveGame() {
        if (sPhase != Phase::Boot) {
            sPhase = Phase::Boot;
            overlay().pushEvent(R"({"type":"game/phase","phase":"menu"})");
        }
        if (AIGetDMAEnableFlag()) {
            sAudioHeld = true;
            AIStopDMA();
        }
    }

    bool exitRequested() {
        return sExitRequested;
    }

    void requestExit() {
        sExitRequested = true;
    }
} // namespace cr::ui
