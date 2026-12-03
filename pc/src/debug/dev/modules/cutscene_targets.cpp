#include "cr/debug/dev/cutscene_targets.hpp"

#include "d/d_com_inf_game.h"

#include <string.h>

namespace cr::dev::cutscenetargets {
    namespace {
        const Cutscene s_cutscenes[] = {
#include "cutscene_table.inc"
        };

        const int s_cutsceneCount = (int) (sizeof(s_cutscenes) / sizeof(s_cutscenes[0]));
    }

    const Cutscene *Cutscenes(int *countOut) {
        if (countOut) {
            *countOut = s_cutsceneCount;
        }
        return s_cutscenes;
    }

    const Cutscene *FindCutscene(const char *event, const char *stage) {
        if (!event) return nullptr;
        for (int i = 0; i < s_cutsceneCount; i++) {
            if (strcmp(s_cutscenes[i].event, event) != 0) continue;
            if (stage && strcmp(s_cutscenes[i].stage, stage) != 0) continue;
            return &s_cutscenes[i];
        }
        return nullptr;
    }

    void Play(const Cutscene &cutscene) {
        if (cutscene.gateSwitch < 0x80) {
            if (dComIfGp_getStageStagInfo()) {
                dComIfGs_offStageSwitch(cutscene.saveTable, cutscene.gateSwitch);
            } else {
                dComIfGs_offSaveSwitch(cutscene.saveTable, cutscene.gateSwitch);
            }
        }
        dComIfGp_setNextStage(cutscene.stage, (s16) cutscene.spawn, (s8) cutscene.room, (s8) cutscene.layer);
    }
}
