/**
 * JUTFader.cpp
 * JUtility - Color Fader
 */

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JUtility/JUTFader.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "cr/core/render/ortho.hpp"
#include "global.h"

#include <algorithm>

#if PLATFORM_PC
#include "cr/core/render/render.hpp"
#include "cr/interp/interp.hpp"
#endif

JUTFader::JUTFader(int x, int y, int width, int height, JUtility::TColor pColor)
    : mColor(pColor), mBox(x, y, x + width, y + height) {
    mStatus = 0;
    field_0x8 = 0;
    field_0xa = 0;
    field_0x24 = 0;
    mEStatus = UNKSTATUS_M1;
}

void JUTFader::control() {
#if PLATFORM_PC
    if (cr::interp::isReplayDraw()) {
        if (mStatus != 1) {
            draw();
        }
        return;
    }
#endif

#if PLATFORM_PC
    const unsigned steps = std::max(1u, cr::interp::ticksThisDraw());
#else
    const unsigned steps = 1;
#endif
    for (unsigned step = 0; step < steps; step++) {
    if (0.0f <= mEStatus) {
        const bool expired = mEStatus <= 0.0f;
        mEStatus -= DELTA_TIME;
        if (expired) {
            mStatus = field_0x24;
            mEStatus = UNKSTATUS_M1;
        }
	}

	if (mStatus == 1) {
		break;
	}
    
	switch (mStatus) {
    case 0:
        mColor.a = 0xFF;
        break;
    case 2:
#if PLATFORM_PC
        if (field_0x8 == 0) {
            mColor.a = 0;
            mStatus = 1;
            break;
        }
#endif
        field_0xa += DELTA_TIME;
        if (field_0xa >= field_0x8) {
            field_0xa = field_0x8;
            mStatus = 1;
        }

        mColor.a = 0xFF - (u8)((field_0xa * 0xFF) / field_0x8);

        break;
    case 3:
#if PLATFORM_PC
        if (field_0x8 == 0) {
            mColor.a = 0xFF;
            mStatus = 0;
            break;
        }
#endif
        field_0xa += DELTA_TIME;
        if (field_0xa >= field_0x8) {
            field_0xa = field_0x8;
            mStatus = 0;
        }

        mColor.a = (u8)((field_0xa * 0xFF) / field_0x8);

        break;
	}
    }
    if (mStatus == 1) {
        return;
    }
	draw();
}

void JUTFader::draw() {
#if PLATFORM_PC
    if (mColor.a == 0) {
        return;
    }

    cr::render::ortho::fullWidthOrtho(nullptr);
    J2DOrthoGraph orthograph(0.0f, 0.0f, 608.0f, 448.0f, -1.0f, 1.0f);
    orthograph.setPort();
    cr::render::ortho::resetOrtho(nullptr);
	orthograph.setColor(mColor);
	orthograph.fillBox(mBox);
#else
    if (mColor.a != 0) {
        J2DOrthoGraph orthograph;
        orthograph.setColor(mColor);
        orthograph.fillBox(mBox);
    }
#endif
}

bool JUTFader::startFadeIn(int param_0) {
    bool statusCheck = mStatus == 0;

    if (statusCheck) {
        mStatus = 2;
        field_0xa = 0;
        field_0x8 = param_0;
    }

    return statusCheck;
}

bool JUTFader::startFadeOut(int param_0) {
    bool statusCheck = mStatus == 1;

    if (statusCheck) {
        mStatus = 3;
        field_0xa = 0;
        field_0x8 = param_0;
    }

    return statusCheck;
}

void JUTFader::setStatus(JUTFader::EStatus i_status, int param_1) {
    switch (i_status) {
    case 0: 
        if (param_1 != 0) {
            field_0x24 = 0;
            mEStatus = param_1;
            break;
        }

        mStatus = 0;
        field_0x24 = 0;
        mEStatus = 0;
        break;
    case 1: 
        if (param_1 != 0) {
            field_0x24 = 1;
            mEStatus = param_1;
            break;
        }

        mStatus = 1;
        field_0x24 = 1;
        mEStatus = 0;
        break;
    }
}

JUTFader::~JUTFader() {}
