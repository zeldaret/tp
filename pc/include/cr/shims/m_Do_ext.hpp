#pragma once

#include "dolphin/types.h"

class mDoExt_3Dline_c;

namespace cr::ext {

void setLineArrays(mDoExt_3Dline_c* pLine, u8 drawIdx, u16 vertCount, bool hasTexCoords);

}
