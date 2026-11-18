#include "cr/debug/dev/cutscene_targets.hpp"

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
}
