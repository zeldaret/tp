#pragma once

namespace cr::dev::cutscenetargets {

struct Cutscene {
    const char* stage;
    int room;
    int layer;
    int spawn;
    const char* event;
    const char* archive;
    int saveTable;
    int gateSwitch;
};

const Cutscene* Cutscenes(int* countOut);
const Cutscene* FindCutscene(const char* event, const char* stage);
const char* CutsceneLabel(const char* event);

}
