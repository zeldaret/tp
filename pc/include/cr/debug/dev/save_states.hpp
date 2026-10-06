#pragma once

namespace cr::dev::savestates {

struct PendingCameraRestore {
    bool   valid;
    cXyz   eye;
    cXyz   center;
    cXyz   up;
    float  fvy;
};

PendingCameraRestore getPendingCamRestore();
void drawPanel(void);
void drawMenuItem(void);
void loadFromDisk(void);

}
