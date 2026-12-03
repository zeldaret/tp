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
    const char* label;
    bool disabled;
};

const Cutscene* Cutscenes(int* countOut);
const Cutscene* FindCutscene(const char* event, const char* stage);
void Play(const Cutscene& cutscene);

}
