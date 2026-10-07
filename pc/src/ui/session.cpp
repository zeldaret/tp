#include "cr/ui/session.hpp"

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

    void enterGame() {
        sPhase = Phase::Game;
        if (sAudioHeld) {
            sAudioHeld = false;
            AIStartDMA();
        }
    }

    void leaveGame() {
        sPhase = Phase::Boot;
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
