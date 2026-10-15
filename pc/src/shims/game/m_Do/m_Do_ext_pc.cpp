#include "cr/shims/m_Do_ext.hpp"

#include "cr/interp/interp.hpp"
#include "m_Do/m_Do_ext.h"

#include <dolphin/gx.h>

namespace cr::ext {

void setLineArrays(mDoExt_3Dline_c* pLine, u8 drawIdx, u16 vertCount, bool hasTexCoords) {
    const u8 cur = cr::interp::isReplayDraw() ? (drawIdx ^ 1) : drawIdx;
    const u8 prev = cur ^ 1;

    cXyz* pPos = pLine->field_0x8[cur];
    mDoExt_3Dline_field_0x10_c* pNrm = pLine->field_0x10[cur];

    float* outPos = static_cast<float*>(cr::interp::frameScratch(vertCount * sizeof(cXyz)));
    signed char* outNrm = static_cast<signed char*>(cr::interp::frameScratch(vertCount * 3));
    if (cr::interp::resolveRibbon(reinterpret_cast<const float*>(pLine->field_0x8[prev]), reinterpret_cast<const float*>(pPos),
                                  reinterpret_cast<const signed char*>(pLine->field_0x10[prev]), reinterpret_cast<const signed char*>(pNrm), vertCount, outPos,
                                  outNrm)) {
        pPos = reinterpret_cast<cXyz*>(outPos);
        pNrm = reinterpret_cast<mDoExt_3Dline_field_0x10_c*>(outNrm);
    }

    GXSetArray(GX_VA_POS, pPos, sizeof(cXyz));
    GXSetArray(GX_VA_NRM, pNrm, 3);
    if (hasTexCoords) {
        GXSetArray(GX_VA_TEX0, pLine->field_0x18[cur], 0x8);
    }
}

}  // namespace cr::ext
