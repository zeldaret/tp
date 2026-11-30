#include "dolphin/types.h"

#include <string.h>

#include "dolphin/gx.h"
#include "rainfall/render/gx_internal/device.hpp"
#include "rainfall/render/gx_internal/internal.h"
#include "rainfall/render/gx_internal/state.h"

#include "cr/shims/j3d.hpp"

namespace cr::j3d {

void currentMtxLoad(u32 regA, u32 regB)
{
	GXSetCurrentMtx(regA & 0x3F);

	rainfall::gx::State* submitState = rainfall::gx::getDevice().SubmitState();

	submitState->texCoordGens[0].mtx = (GXTexMtx)((regA >> 6) & 0x3F);
	submitState->texCoordGens[1].mtx = (GXTexMtx)((regA >> 12) & 0x3F);
	submitState->texCoordGens[2].mtx = (GXTexMtx)((regA >> 18) & 0x3F);
	submitState->texCoordGens[3].mtx = (GXTexMtx)((regA >> 24) & 0x3F);
	submitState->texCoordGens[4].mtx = (GXTexMtx)(regB & 0x3F);
	submitState->texCoordGens[5].mtx = (GXTexMtx)((regB >> 6) & 0x3F);
	submitState->texCoordGens[6].mtx = (GXTexMtx)((regB >> 12) & 0x3F);
	submitState->texCoordGens[7].mtx = (GXTexMtx)((regB >> 18) & 0x3F);

	rainfall::gx::state::setDirty(submitState, rainfall::gx::dirty::Texgen | rainfall::gx::dirty::Matrix);
}

void resetTevColors(void)
{
	const GXColor white = { 255, 255, 255, 255 };
	for (int i = 0; i < 4; i++) {
		GXSetTevKColor((GXTevKColorID)i, white);
	}

	const GXColorS10 defaultTevColor = { 255, 255, 255, 255 };
	for (int i = 0; i < 4; i++) {
		GXSetTevColorS10((GXTevRegID)i, defaultTevColor);
	}
}

void waterProjTexMtx(f32 dst[3][4], const f32 proj[4][4], f32 scaleS, f32 scaleT,
                                  f32 transS, f32 transT)
{
	memset(dst, 0, sizeof(f32) * 12);
	dst[0][0] = proj[0][0] * scaleS;
	dst[0][2] = proj[0][2] * scaleS - transS;
	dst[1][1] = proj[1][1] * scaleT;
	dst[1][2] = proj[1][2] * scaleT - transT;
	dst[2][2] = -1.0f;
}

}
