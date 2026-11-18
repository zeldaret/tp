#include "cr/debug/dev/cutscene_targets.hpp"

#include <string.h>

namespace cr::dev::cutscenetargets {
    namespace {
        const Cutscene s_cutscenes[] = {
#include "cutscene_table.inc"
        };

        struct Label {
            const char *event;
            const char *name;
        };

        const Label s_labels[] = {
            {"demo98_00", "Intro"},
            {"demo01", "Opening"},
            {"demo04", "Ordon attacked"},
            {"demo04_01", "Link dragged into the Twilight"},
            {"demo04_02", "Midna meets wolf Link"},
            {"demo07_02", "Meeting Zelda"},
            {"demo19_01", "Telma's Bar"},
            {"demo25_01", "Zant boss intro"},
            {"demo26", "Castle barrier broken"},
            {"demo27_01", "Ganondorf throne room"},
            {"demo30_01", "Ganondorf defeated"},
            {"demo30_02", "Mirror shattered"},
            {"demo28_03", "Ending"},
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

    const char *CutsceneLabel(const char *event) {
        if (!event) return nullptr;
        for (const Label &label: s_labels) {
            if (strcmp(label.event, event) == 0) return label.name;
        }
        return nullptr;
    }
}
