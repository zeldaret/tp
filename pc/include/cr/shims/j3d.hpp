#pragma once

#include "dolphin/types.h"

namespace cr::j3d {

void currentMtxLoad(u32 regA, u32 regB);
void resetTevColors(void);
void waterProjTexMtx(f32 dst[3][4], const f32 proj[4][4], f32 scaleS, f32 scaleT,
                     f32 transS, f32 transT);

}
