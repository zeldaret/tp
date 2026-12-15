// d_particle is odd in that it doesn't appear to include dolzel.pch.
// It uses ...data pooling, but weak data from the PCH (e.g. Z2Calc::cNullVec)
// isn't present like would be expected for a TU using pooling.
//
// Note that it _is_ possible that it does include the PCH and there's just some
// not-yet-understood behavior causing the weak data to be stripped anyway.
// Notably, TWW's version of this TU _does_ use the PCH, but it also includes
// weak data from it (unlike here).

#include "d/d_particle.h"
#include "d/d_jnt_col.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"
#include "JSystem/J3DGraphAnimator/J3DMaterialAnm.h"
#include "JSystem/JParticle/JPAEmitterManager.h"
#include "JSystem/JParticle/JPAResourceManager.h"
#include "JSystem/JMath/JMATrigonometric.h"
#include "d/d_s_play.h"
#include <cstdio>
#include "d/d_com_inf_game.h"
#include "m_Do/m_Do_lib.h"
#include "m_Do/m_Do_graphic.h"
#include "f_op/f_op_actor_mng.h"
#include "d/actor/d_a_player.h"
#include "SSystem/SComponent/c_math.h"

#if DEBUG
//#pragma nosyminline on
#endif

extern dPa_particleTracePcallBack_c JPTracePCB4;

void dPa_cleanupGX() {
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXEnableTexOffsets(GX_TEXCOORD0, GX_ENABLE, GX_ENABLE);
    GXEnableTexOffsets(GX_TEXCOORD1, GX_ENABLE, GX_ENABLE);
    GXEnableTexOffsets(GX_TEXCOORD2, GX_ENABLE, GX_ENABLE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetCoPlanar(GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGBA, GX_RGB8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_RGB8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_CLR_RGBA, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_CLR_RGBA, GX_F32, 0);
    GXSetCurrentMtx(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetNumChans(0);
}

dPa_followEcallBack::dPa_followEcallBack(u8 param_0, u8 param_1) {
    field_0x11 = param_0;
    field_0x12 = param_1;
    field_0x13 = 0;
    mpEmitter = NULL;
}

void dPa_followEcallBack::execute(JPABaseEmitter* i_emitter) {
    if ((field_0x12 == 0) && ((field_0x10 & 2) == 0)) {
        i_emitter->setGlobalTranslation(mpPosition->x, mpPosition->y, mpPosition->z);
        if (mpRotation != NULL) {
            JGeometry::TVec3<s16> rot(mpRotation->x, mpRotation->y, mpRotation->z);
            i_emitter->setGlobalRotation(rot);
        }
    }

    if (i_emitter->isEnableDeleteEmitter()) {
        end();
    }

    if (isEnd()) {
        s16 globalAlpha = i_emitter->getGlobalAlpha();
        cLib_chaseS(&globalAlpha, 1, 4);
        i_emitter->setGlobalAlpha(globalAlpha);
    }
}

void dPa_followEcallBack::draw(JPABaseEmitter* i_emitter) {
    if (i_emitter->getGroupID() == dPa_control_c::dPa_GROUP_PROJECTION_e) {}
}

void dPa_followEcallBack::setup(JPABaseEmitter* i_emitter, cXyz const* i_pos,
                                csXyz const* i_rot, s8) {
    remove();

    if (field_0x13 == 0) {
        mpEmitter = i_emitter;
        i_emitter->becomeImmortalEmitter();
    }

    if (field_0x12 == 0) {
        if (field_0x11 != 0) {
            i_emitter->becomeContinuousParticle();
        }
        mpPosition = i_pos;
        mpRotation = i_rot;
        field_0x10 = 0;
    }
}

void dPa_followEcallBack::end() {
    if (mpEmitter != NULL) {
        mpEmitter->becomeInvalidEmitter();
        mpEmitter->quitImmortalEmitter();
        mpEmitter->setEmitterCallBackPtr(NULL);
        field_0x10 |= (u8)1;
        mpEmitter = NULL;
    }
}

u32 dummy(JPABaseEmitter* i_emitter) {
    return i_emitter->getAge();
}

dPa_modelEcallBack dPa_modelEcallBack::mEcallback;

dPa_modelPcallBack dPa_modelEcallBack::mPcallback;

dPa_modelEcallBack::model_c* dPa_modelEcallBack::mModel;

#if DEBUG
u8 dPa_modelEcallBack::mNum;
#endif

static u8 struct_80450E9C;
static u8 struct_80450E9D;

void dPa_light8EcallBack::setup(JPABaseEmitter* i_emitter, cXyz const* i_pos, csXyz const* i_rot, s8 param_3) {
    UNUSED(i_pos);
    UNUSED(i_rot);
    UNUSED(param_3);
    i_emitter->setDrawTimes(2);
    i_emitter->setParticleCallBackPtr(dPa_control_c::getLight8PcallBack());
}

void dPa_gen_b_light8EcallBack::setup(JPABaseEmitter* i_emitter, cXyz const* i_pos, csXyz const* i_rot, s8 param_3) {
    UNUSED(i_pos);
    UNUSED(i_rot);
    UNUSED(param_3);
    i_emitter->setDrawTimes(2);
    i_emitter->setParticleCallBackPtr(dPa_control_c::getGen_b_Light8PcallBack());
    i_emitter->setUserWork(param_3);
}

void dPa_gen_d_light8EcallBack::setup(JPABaseEmitter* i_emitter, cXyz const* i_pos, csXyz const* i_rot, s8 param_3) {
    UNUSED(i_pos);
    UNUSED(i_rot);
    UNUSED(param_3);
    i_emitter->setDrawTimes(2);
    i_emitter->setParticleCallBackPtr(dPa_control_c::getGen_d_Light8PcallBack());
    i_emitter->setUserWork(param_3);
}

static void dPa_group_id_change(u32* i_userwork, u8* o_groupID) {
    if (*o_groupID >= 15) {
        return;
    }

    if (*i_userwork & 1) {
        *o_groupID = 0;
    } else if (*i_userwork & 2) {
        *o_groupID = 1;
    } else if (*i_userwork & 4) {
        *o_groupID = 2;
    } else if (*i_userwork & 8) {
        *o_groupID = 3;
    } else if (*i_userwork & 0x4000) {
        *o_groupID = 4;
    } else if (*i_userwork & 0x8000) {
        *o_groupID = 5;
    }

    if (*i_userwork & 0x10) {
        switch(*o_groupID) {
        case 0:
            *o_groupID = 8;
            break;
        case 1:
            *o_groupID = 9;
            break;
        case 2:
            *o_groupID = 10;
            break;
        case 3:
            *o_groupID = 11;
            break;
        case 4:
            *o_groupID = 6;
            break;
        case 5:
            *o_groupID = 7;
            break;
        }
    }

    if (*i_userwork & 0x80) {
        *o_groupID = 13;
    } else if (*i_userwork & 0x1000) {
        *o_groupID = 12;
    } else if (*i_userwork & 0x2000) {
        *o_groupID = 14;
    }
}

static void initiateLighting8(GXColor& color, s16 param_1) {
    GXSetChanCtrl(GX_COLOR0, true, GX_SRC_REG, GX_SRC_VTX, 0xfe, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, false, GX_SRC_REG, GX_SRC_VTX, 0xfe, GX_DF_CLAMP, GX_AF_SPOT);

    s32 r, g, b;
    GXColor amb_color;
    amb_color.r = (param_1 & 0x1F) << 1;
    amb_color.g = ((param_1 >> 5) & 0x1F) << 1;
    amb_color.b = ((param_1 >> 10) & 0x1F) << 1;

    if (daPy_py_c::checkNowWolfPowerUp()) {
        f32 bg_amb_ratio = (g_env_light.bg_amb_col[0].r / 255.0f);
        amb_color.r = (((param_1 & 0x1F) << 1) + 0x10) * (4.0f * (bg_amb_ratio));

        bg_amb_ratio = (g_env_light.bg_amb_col[0].g / 255.0f);
        amb_color.g = ((((param_1 >> 5) & 0x1F) << 1) + 0x10) * (4.0f * (bg_amb_ratio));

        bg_amb_ratio = (g_env_light.bg_amb_col[0].b / 255.0f);
        amb_color.b = ((((param_1 >> 10) & 0x1F) << 1) + 0x10) * (4.0f * (bg_amb_ratio));
    }

    if (amb_color.r == 0x3e) {
        amb_color.r = color.r & 0xFF;
    }
    if (amb_color.g == 0x3e) {
        amb_color.g = color.g & 0xFF;
    }
    if (amb_color.b == 0x3e) {
        amb_color.b = color.b & 0xFF;
    }

    GXSetChanAmbColor(GX_COLOR0A0, amb_color);
    GXSetChanMatColor(GX_COLOR0A0, g_whiteColor);
}

static void initiate_b_Lighting8(GXColor& amb_color) {
    GXSetChanCtrl(GX_COLOR0, true, GX_SRC_REG, GX_SRC_VTX, 0xfe, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, false, GX_SRC_REG, GX_SRC_VTX, 0xfe, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanAmbColor(GX_COLOR0A0, amb_color);
    GXSetChanMatColor(GX_COLOR0A0, g_whiteColor);
}

static void drawFirst(JPABaseEmitter* i_emitter) {
    GXSetColorUpdate(false);
    GXSetAlphaCompare(GX_GEQUAL, i_emitter->getGlobalAlpha(), GX_AOP_OR, GX_GEQUAL, i_emitter->getGlobalAlpha());
    GXSetZMode(true, GX_LEQUAL, true);
    GXSetZCompLoc(false);
}

static void drawFirst_l8(JPABaseEmitter* i_emitter) {
    UNUSED(i_emitter);
    GXSetColorUpdate(false);
}

static void dummy2() {
    // fixes weak function order for debug
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
}

static void drawSecond_light8(JPABaseEmitter* i_emitter) {
    GXColor globalPrmColor;
    i_emitter->getGlobalPrmColor(&globalPrmColor);

    s16 sVar3 = globalPrmColor.r;
    sVar3 <<= 8;
    sVar3 = sVar3 + globalPrmColor.g;

    dScnKy_env_light_c* envLight = dKy_getEnvlight();

    dKy_setLight_nowroom_grass(dComIfGp_roomControl_getStayNo(), 0.0f);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET);
    GXSetNumChans(1);

    GXColor color;
    color.r = envLight->bg_amb_col[0].r;
    color.g = envLight->bg_amb_col[0].g;
    color.b = envLight->bg_amb_col[0].b;
    color.a = envLight->bg_amb_col[0].a;
    initiateLighting8(color, sVar3);

    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c);
    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, true, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
}

static void drawSecond_b_light8(JPABaseEmitter* i_emitter) {
    UNUSED(i_emitter);

    dScnKy_env_light_c* envLight = dKy_getEnvlight();
    dKy_setLight_nowroom(dComIfGp_roomControl_getStayNo());
    GXSetColorUpdate(true);
    GXSetNumChans(1);

    GXColor amb_color;
    if (i_emitter->getUserWork() == NULL) {
        amb_color.r = envLight->actor_amb_col.r;
        amb_color.g = envLight->actor_amb_col.g;
        amb_color.b = envLight->actor_amb_col.b;
        amb_color.a = envLight->actor_amb_col.a;
    } else {
        amb_color.r = envLight->bg_amb_col[0].r;
        amb_color.g = envLight->bg_amb_col[0].g;
        amb_color.b = envLight->bg_amb_col[0].b;
        amb_color.a = envLight->bg_amb_col[0].a;
    }

    initiate_b_Lighting8(amb_color);

    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C1, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, true, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, true, GX_TEVPREV);
}

static void static_light8EcallBack(JPABaseEmitter* i_emitter) {
    GXFlush();
    GXLoadPosMtxImm(j3dSys.getViewMtx(), 0);
    GXLoadNrmMtxImm(j3dSys.getViewMtx(), 0);
    GXInvalidateVtxCache();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGBA, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_CLR_RGB, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_F32, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    switch (i_emitter->getDrawCount()) {
    case 1:
        drawFirst(i_emitter);
        break;
    case 2:
        drawSecond_light8(i_emitter);
        break;
    }
}

static void static_gen_b_light8EcallBack(JPABaseEmitter* i_emitter) {
    GXFlush();
    Mtx identity;
    MTXIdentity(identity);
    GXLoadPosMtxImm(identity, 0);
    GXLoadNrmMtxImm(identity, 0);
    GXInvalidateVtxCache();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGBA, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_CLR_RGB, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_F32, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    switch (i_emitter->getDrawCount()) {
    case 1:
        drawFirst_l8(i_emitter);
        break;
    case 2:
        drawSecond_b_light8(i_emitter);
        break;
    }
}

static void static_gen_d_light8EcallBack(JPABaseEmitter* i_emitter) {
    GXFlush();
    GXLoadPosMtxImm(j3dSys.getViewMtx(), 0);
    GXLoadNrmMtxImm(j3dSys.getViewMtx(), 0);
    GXInvalidateVtxCache();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGBA, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_CLR_RGB, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_F32, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    switch (i_emitter->getDrawCount()) {
    case 1:
        drawFirst_l8(i_emitter);
        break;
    case 2:
        drawSecond_b_light8(i_emitter);
        break;
    }
}

void dPa_light8EcallBack::draw(JPABaseEmitter* i_emitter) {
    static_light8EcallBack(i_emitter);
}

void dPa_gen_b_light8EcallBack::draw(JPABaseEmitter* i_emitter) {
    static_gen_b_light8EcallBack(i_emitter);
}

void dPa_gen_d_light8EcallBack::draw(JPABaseEmitter* i_emitter) {
    static_gen_d_light8EcallBack(i_emitter);
}

static void dPa_setWindPower(JPABaseParticle* i_particle) {
    f32 power;
    JGeometry::TVec3<f32> sp48;
    JGeometry::TVec3<f32> pos;
    JGeometry::TVec3<f32> sp30;
    cXyz direction;

    i_particle->getOffsetPosition(&pos);
    dKyw_get_AllWind_vec((cXyz*)&pos, &direction, &power);
    direction.y = 0.65f;
    pos += JGeometry::TVec3<f32>(direction * (9.0f * power));
    i_particle->setOffsetPosition(pos);
}

void dPa_modelPcallBack::draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    Mtx m;
    Mtx rot_mtx;
    JGeometry::TVec3<f32> pos;
    JGeometry::TVec3<f32> aTStack_24;
    JGeometry::TVec3<f32> aTStack_30;
    JGeometry::TVec3<f32> aTStack_36;
    JGeometry::TVec3<f32> scale;

    MTXIdentity(m);
    MTXIdentity(rot_mtx);

    f32 rot = -90.0f / 16384.0f * i_particle->getRotateAngle();
    if (rot) {
        switch(dPa_modelEcallBack::getRotAxis(i_emitter)) {
        case 0:
            MTXRotRad(rot_mtx, 'y', DEG_TO_RAD(rot));
            break;
        case 1:
            MTXRotRad(rot_mtx, 'x', DEG_TO_RAD(rot));
            break;
        case 2:
            MTXRotRad(rot_mtx, 'z', DEG_TO_RAD(rot));
            break;
        case 3:
            Vec vec = {1.0f, 1.0f, 1.0f};
            MTXRotAxisRad(rot_mtx, &vec, DEG_TO_RAD(rot));
        }

        MTXConcat(m, rot_mtx, m);
    }

    i_particle->getGlobalPosition(&pos);
    m[0][3] = pos.x;
    m[1][3] = pos.y;
    m[2][3] = pos.z;

    i_emitter->getGlobalParticleScale(&scale);
    scale.x *= i_particle->getParticleScaleX();
    scale.y *= i_particle->getParticleScaleY();
    Mtx scale_mtx;
    scale.z = scale.x;
    MTXScale(scale_mtx, scale.x, scale.y, scale.z);
    MTXConcat(m, scale_mtx, m);

    dPa_modelEcallBack::drawModel(i_emitter, m);
    i_particle->setInvisibleParticleFlag();
}

bool dPa_modelEcallBack::model_c::set(J3DModelData* i_modelData, const dKy_tevstr_c& i_tevstr,
                                      u8 i_rotAxis, void* i_anm, u8 param_4, u8 i_anmFrame) {
    if (mModelData != NULL) {
        return false;
    }

    mModelData = i_modelData;
    #if DEBUG
    mTevstr = i_tevstr;
    #else
    mTevstr.mLightObj = i_tevstr.mLightObj;

    // Fakematch: Supposedly dKy_tevstr_c::operator= but it's too big to inline
    J3DLightObj* end;
    J3DLightObj* src;
    J3DLightObj* dst;
    dst = (J3DLightObj*)mTevstr.mLights;
    src = (J3DLightObj*)i_tevstr.mLights;
    end = mTevstr.mLights + 6;
    do {
        *dst = *src;
        dst++;
        src++;
    } while (dst < end);
    mTevstr.field_0x32c = i_tevstr.field_0x32c;
    mTevstr.mLightPosWorld = i_tevstr.mLightPosWorld;
    mTevstr.field_0x344 = i_tevstr.field_0x344;
    typedef struct Arr{
        int field_0x0[2];
    } Arr;
    *(Arr*)&mTevstr.AmbCol = *(Arr*)&i_tevstr.AmbCol;
    *(Arr*)&mTevstr.FogCol = *(Arr*)&i_tevstr.FogCol;
    *(Arr*)&mTevstr.TevColor = *(Arr*)&i_tevstr.TevColor;
    *(int*)&mTevstr.TevKColor = *(int*)&i_tevstr.TevKColor;
    *(int*)&mTevstr.mLightInf = *(int*)&i_tevstr.mLightInf;

    mTevstr.mFogStartZ = i_tevstr.mFogStartZ;
    mTevstr.mFogEndZ = i_tevstr.mFogEndZ;
    mTevstr.pat_ratio = i_tevstr.pat_ratio;
    mTevstr.field_0x374 = i_tevstr.field_0x374;
    mTevstr.Material_id = i_tevstr.Material_id;
    mTevstr.Type = i_tevstr.Type;
    mTevstr.mInitTimer = i_tevstr.mInitTimer;
    mTevstr.UseCol = i_tevstr.UseCol;
    mTevstr.PrevCol = i_tevstr.PrevCol;
    mTevstr.wether_pat1 = i_tevstr.wether_pat1;
    mTevstr.wether_pat0 = i_tevstr.wether_pat0;
    mTevstr.room_no = i_tevstr.room_no;
    mTevstr.YukaCol = i_tevstr.YukaCol;
    mTevstr.mLightMode = i_tevstr.mLightMode;
    mTevstr.Material_use_fg = i_tevstr.Material_use_fg;
    mTevstr.field_0x384 = i_tevstr.field_0x384;
    mTevstr.field_0x385 = i_tevstr.field_0x385;
    #endif

    mRotAxis = i_rotAxis;
    mAnmFrame = i_anmFrame;
    mAnm = (J3DAnmBase*)i_anm;
    field_0x392 = param_4;

    return true;
}

void dPa_modelEcallBack::model_c::setup() {
    JUT_ASSERT(1284, mModelData != NULL);

    if (mAnm != NULL) {
        if (field_0x392 == 0) {
            J3DAnmTexPattern* pattern = (J3DAnmTexPattern*)mAnm;
            pattern->searchUpdateMaterialID(mModelData);
            pattern->setFrame(mAnmFrame);
            mModelData->entryTexNoAnimator(pattern);
        } else {
            J3DAnmTevRegKey* tevRegKey = (J3DAnmTevRegKey*)mAnm;
            tevRegKey->searchUpdateMaterialID(mModelData);
            tevRegKey->setFrame(mAnmFrame);
            mModelData->entryTevRegAnimator(tevRegKey);
        }
    }

    mModelData->syncJ3DSys();
    J3DShape::resetVcdVatCache();
}

void dPa_modelEcallBack::model_c::cleanup() {
    if (mAnm == NULL) {
        return;
    }

    if (field_0x392 == 0) {
        J3DAnmTexPattern* anm = (J3DAnmTexPattern*)mAnm;
        mModelData->removeTexNoAnimator(anm);
    } else {
        J3DAnmTevRegKey* anm = (J3DAnmTevRegKey*)mAnm;
        mModelData->removeTevRegAnimator(anm);
    }
}

void dPa_modelEcallBack::model_c::draw(Mtx i_mtx) {
    J3DJoint* joint = mModelData->getJointNodePointer(0);
    for (J3DMaterial* material = joint->getMesh(); material != NULL; material = material->getNext())
    {
        material->loadSharedDL();
        material->getShape()->loadPreDrawSetting();

        if (material->getMaterialAnm() != NULL) {
            material->getMaterialAnm()->calc(material);
        }
    
        material->calc(i_mtx);
        u16 texNo = material->getTevBlock()->getTexNo(0);
        mModelData->getTexture()->loadGX(texNo, GX_TEXMAP0);

        dKy_setLight_again();
        dKy_Global_amb_set(&mTevstr);
        dKy_GxFog_tevstr_set(&mTevstr);

        Mtx draw_mtx;
        MTXConcat(j3dSys.getViewMtx(), i_mtx, draw_mtx);
        GXLoadPosMtxImm(draw_mtx, 0);
        GXLoadNrmMtxImm(draw_mtx, 0);
        material->getShape()->simpleDrawCache();
    }
}

void dPa_modelEcallBack::draw(JPABaseEmitter* i_emitter) {
    if (i_emitter->isEnableDeleteEmitter()) {
        i_emitter->quitImmortalEmitter();
        i_emitter->setEmitterCallBackPtr(NULL);
        i_emitter->setParticleCallBackPtr(NULL);
        resetModel(i_emitter);
    } else {
        setupModel(i_emitter);
    }
}

void dPa_modelEcallBack::setup(JPABaseEmitter* i_emitter, cXyz const* i_pos, csXyz const* i_rot, s8 param_3) {
    i_emitter->setEmitterCallBackPtr(NULL);
    if (mModel != NULL) {
        for (int var_r30 = 0; var_r30 < struct_80450E9C; var_r30++) {
            struct_80450E9D %= struct_80450E9C;
            if (mModel[struct_80450E9D].getModelData() == NULL) {
                i_emitter->setUserWork(struct_80450E9D++);
                i_emitter->setParticleCallBackPtr(&mPcallback);
                return;
            }
            struct_80450E9D++;
        }
    }
}

void dPa_modelEcallBack::create(u8 param_0) {
    mModel = new model_c[param_0];
    struct_80450E9C = param_0;
    struct_80450E9D = 0;
}

void dPa_modelEcallBack::remove() {
    if (mModel != NULL) {
        delete [] mModel;
        mModel = NULL;
    }
}

int dPa_modelEcallBack::setModel(JPABaseEmitter* i_emitter, J3DModelData* i_modelData,
                                 dKy_tevstr_c const& i_tevstr, u8 i_rotAxis, void* i_anm,
                                 u8 param_5, u8 i_anmFrame) {
    JUT_ASSERT(1478, i_modelData != NULL);

    model_c* pModel = getModel(i_emitter);
    if (pModel != NULL) {
        pModel->set(i_modelData, i_tevstr, i_rotAxis, i_anm, param_5, i_anmFrame);
        i_emitter->setEmitterCallBackPtr((JPAEmitterCallBack*)&mEcallback);
        i_emitter->becomeImmortalEmitter();
        return 1;
    }

    return 0;
}

void dPa_modelEcallBack::resetModel(JPABaseEmitter* i_emitter) {
    JUT_ASSERT(1507, i_emitter != NULL);
    
    model_c* pModel = getModel(i_emitter);
    if (pModel) {
        pModel->reset();
    }
}

void dPa_modelEcallBack::setupModel(JPABaseEmitter* i_emitter) {
    JUT_ASSERT(1524, i_emitter != NULL);
    
    model_c* pModel = getModel(i_emitter);
    if (pModel) {
        pModel->setup();
    }
}

void dPa_modelEcallBack::drawModel(JPABaseEmitter* i_emitter, Mtx i_mtx) {
    JUT_ASSERT(1542, i_emitter != NULL);
    
    model_c* pModel = getModel(i_emitter);
    if (pModel) {
        pModel->draw(i_mtx);
    }
}

void dPa_modelEcallBack::cleanupModel(JPABaseEmitter* i_emitter) {
    JUT_ASSERT(1559, i_emitter != NULL);
    
    model_c* pModel = getModel(i_emitter);
    if (pModel) {
        pModel->cleanup();
    }

    dPa_cleanupGX();
}

dPa_modelEcallBack::model_c* dPa_modelEcallBack::getModel(JPABaseEmitter* i_emitter) {
    if (mModel != NULL && i_emitter != NULL && i_emitter->getUserWork() != 0xFFFFFFFF) {
        JUT_ASSERT(1585, i_emitter->getUserWork() < mNum);
        return mModel + i_emitter->getUserWork();
    }

    return NULL;
}

u8 dPa_modelEcallBack::getRotAxis(JPABaseEmitter* i_emitter) {
    JUT_ASSERT(1602, i_emitter != NULL);
    
    model_c* pModel = getModel(i_emitter);
    if (pModel) {
        return pModel->getRotAxis();
    }

    return 0;
}

void dPa_selectTexEcallBack::draw(JPABaseEmitter* i_emitter) {
    i_emitter->loadTexture(mTexNo, GX_TEXMAP0);
}

dPa_simpleEcallBack::dPa_simpleEcallBack() {
    mEmitter = NULL;
    mDataNum = 0;
}

void dPa_simpleEcallBack::executeAfter(JPABaseEmitter* i_emitter) {
    int currentCreateNumber = i_emitter->getCurrentCreateNumber();
    if (currentCreateNumber <= 0) {
        mDataNum = 0;
    } else {
        dPa_simpleData_c* pData = mData;
        i_emitter->playCreateParticle();

        for (; mDataNum != 0; mDataNum--) {
            Vec local_3c;
            if ((int)mDoLib_clipper::clip(j3dSys.getViewMtx(), pData->mPosition, 200.0f) == 0) {
                JGeometry::TVec3<f32> local_trans;
                i_emitter->getLocalTranslation(&local_trans);
                i_emitter->setGlobalTranslation(pData->mPosition.x, pData->mPosition.y + local_trans.y, pData->mPosition.z);
                i_emitter->setGlobalPrmColor(pData->mPrmColor.r, pData->mPrmColor.g, pData->mPrmColor.b);
                i_emitter->setGlobalAlpha(pData->mPrmColor.a);
                i_emitter->setGlobalEnvColor(pData->mEnvColor.r, pData->mEnvColor.g, pData->mEnvColor.b);

                for (int i = 0; i < currentCreateNumber; i++) {
                    JPABaseParticle* particle;
                    if ((particle = (JPABaseParticle*)i_emitter->createParticle()) == NULL) {
                        break;
                    }
                    particle->setOffsetPosition(pData->mPosition.x, pData->mPosition.y + local_trans.y, pData->mPosition.z);
                }
            }

            pData++;
        }
    }

    i_emitter->stopCreateParticle();
}

void dPa_simpleEcallBack::draw(JPABaseEmitter* i_emitter) {
    if (i_emitter->getGroupID() != dPa_control_c::dPa_GROUP_PROJECTION_e && i_emitter->getGroupID() != dPa_control_c::dPa_GROUP_FOG_PRI4_e) {
        if (i_emitter->getGroupID() == dPa_control_c::dPa_GROUP_FOG_SCREEN_e) {}
    }
}

JPABaseEmitter* dPa_simpleEcallBack::create(JPAEmitterManager* i_mng, u16 i_id, u8 i_groupID) {
    mEmitter = NULL;
    mGroupID = i_groupID;
    mID = i_id;
    mMaxDataNum = 32;
    mData = new dPa_simpleData_c[mMaxDataNum];
    JUT_ASSERT(1747, mData != NULL);
    createEmitter(i_mng);
    return mEmitter;
}

dPa_simpleData_c::~dPa_simpleData_c() {}

dPa_simpleData_c::dPa_simpleData_c() {}

JPABaseEmitter* dPa_simpleEcallBack::createEmitter(JPAEmitterManager* i_mng) {
    u8 rm_id = dPa_control_c::getRM_ID(mID);
    JPAResourceManager* res_mgr = i_mng->getResourceManager(rm_id);
    u32 userwork = res_mgr->getResUserWork(mID);

    if (mEmitter == NULL) {
        static JGeometry::TVec3<f32> pos(0.0f, 0.0f, 0.0f);

        mEmitter = i_mng->createSimpleEmitterID(pos, mID, mGroupID, dPa_control_c::getRM_ID(mID), NULL, NULL);
        if (mEmitter == NULL) {
            return NULL;
        }

        if ((userwork & 0x100) != 0) {
            mEmitter->setParticleCallBackPtr(dPa_control_c::getFsenthPcallBack());
        }

        mEmitter->setEmitterCallBackPtr(this);
        mEmitter->becomeContinuousParticle();
        mEmitter->stopCreateParticle();
    }

    return mEmitter;
}

u32 dPa_simpleEcallBack::set(cXyz const* i_pos, dKy_tevstr_c const* i_tevstr, u8 i_prmAlpha,
                             GXColor const& i_prmColor, GXColor const& i_envColor, int i_envAlpha,
                             f32 i_ratio) {
    f32 fVar1;
    f32 dVar7 = i_ratio;
    if (i_tevstr != NULL && i_tevstr->Material_use_fg != 124) {
        OS_REPORT("\x1b[43;30mSimple Particle tevstr nonset !!\n");
        return 0;
    }

    // FAKEMATCH: Debug indicates this temporary is fake and mData is used directly, but doing this
    //            causes an r3/r4 regswap on GCN retail
    dPa_simpleData_c* pData = mData;
    if (pData == NULL || mDataNum >= mMaxDataNum) {
        if (pData == NULL) {
            OS_REPORT("\x1b[43;30mSimple Particle Nothing !!\n");
        } else {
            OS_REPORT("\x1b[43;30mSimple Particle Set Over !!\n");
        }

        return 0;
    }

    pData = mData + mDataNum;
    pData->mPosition = *i_pos;

    u8 rm_id = dPa_control_c::getRM_ID(mID);
    JPAResourceManager* manager = dPa_control_c::getEmitterManager()->getResourceManager(rm_id);

    u32 userwork = manager->getResUserWork(mID);
    if (((userwork & 0xEF0000) >> 16) < 100) {
        dVar7 = ((userwork & 0xEF0000) >> 16) / 99.0f;
    }

    if (((userwork & 0xEF0000) >> 16) < 100) {
        dVar7 = ((userwork & 0xEF0000) >> 16) / 99.0f;
    }

    if ((userwork & 0x20) != 0) {
        GXColor envcolor;
        GXColor prmcolor;
        GXColor local_64 = {0xff, 0xff, 0xff, 0xff};
        GXColor local_68 = {0xff, 0xff, 0xff, 0xff};
        if (IS_REF_NONNULL(i_envColor)) {
            local_64 = i_envColor;
        }

        if (IS_REF_NONNULL(i_prmColor)) {
            local_68 = i_prmColor;
        }

        dKy_ParticleColor_get_actor((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &envcolor, &prmcolor,
                                    &local_64, &local_68, dVar7);
        pData->mPrmColor.r = prmcolor.r;
        pData->mPrmColor.g = prmcolor.g;
        pData->mPrmColor.b = prmcolor.b;
        pData->mEnvColor.r = envcolor.r;
        pData->mEnvColor.g = envcolor.g;
        pData->mEnvColor.b = envcolor.b;
    } else if ((userwork & 0x40) != 0) {
        GXColor envcolor;
        GXColor prmcolor;
        GXColor local_74 = {0xff, 0xff, 0xff, 0xff};
        GXColor local_78 = {0xff, 0xff, 0xff, 0xff};
        if (IS_REF_NONNULL(i_envColor)) {
            local_74 = i_envColor;
        }

        if (IS_REF_NONNULL(i_prmColor)) {
            local_78 = i_prmColor;
        }

        dKy_ParticleColor_get_bg((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &envcolor, &prmcolor, &local_74, &local_78,
                                 dVar7);
        f32 work__ratio = g_env_light.bg_light_influence + (1.0f - g_env_light.bg_light_influence) * dVar7;
        OS_REPORT("\nwork__ratio=[%f]", work__ratio);

        envcolor = dKy_light_influence_col(&envcolor, work__ratio);
        prmcolor = dKy_light_influence_col(&prmcolor, work__ratio);

        pData->mPrmColor.r = prmcolor.r;
        pData->mPrmColor.g = prmcolor.g;
        pData->mPrmColor.b = prmcolor.b;
        pData->mEnvColor.r = envcolor.r;
        pData->mEnvColor.g = envcolor.g;
        pData->mEnvColor.b = envcolor.b;
    } else {
        if (IS_REF_NONNULL(i_prmColor)) {
            pData->mPrmColor.r = i_prmColor.r;
            pData->mPrmColor.g = i_prmColor.g;
            pData->mPrmColor.b = i_prmColor.b;
        }

        if (IS_REF_NONNULL(i_envColor)) {
            pData->mEnvColor.r = i_envColor.r;
            pData->mEnvColor.g = i_envColor.g;
            pData->mEnvColor.b = i_envColor.b;
        }
    }

    pData->mPrmColor.a = i_prmAlpha;
    pData->mEnvColor.a = i_envAlpha;
    mDataNum++;
    return 1;
}

void dPa_windPcallBack::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    dPa_setWindPower(i_particle);
}

void dPa_control_c::level_c::emitter_c::onActive() {
    mStatus |= (u8)1;

    if (dComIfGp_event_runCheck()) {
        onEventMove();
    } else {
        offEventMove();
    }
}

void dPa_control_c::level_c::emitter_c::entry(u32 i_id, u16 i_name, JPABaseEmitter* i_emitter,
                                              dPa_levelEcallBack* i_callback) {
    mId = i_id;
    mNameId = i_name;
    onActive();
    mEmitter = i_emitter;
    mCallback = i_callback;
    mPre = NULL;
    mNext = NULL;
    mEmitter->becomeImmortalEmitter();
}

void dPa_control_c::level_c::emitter_c::cleanup() {
    JPAEmitterCallBack* callback_ptr = mEmitter->getEmitterCallBackPtr();
    if (mCallback != NULL) {
        mCallback->cleanup();

        if (mEmitter->getEmitterCallBackPtr() != NULL) {
            OS_REPORT("\x1b[32mdPa_control_c::level_c::emitter_c::cleanup emitte\n\x1b[m");
        }
    }

    if (callback_ptr != dPa_control_c::getGen_b_Light8EcallBack() &&
         callback_ptr != dPa_control_c::getGen_d_Light8EcallBack() &&
         callback_ptr != dPa_control_c::getLight8EcallBack())
    {
        mEmitter->setEmitterCallBackPtr(NULL);
        JPAParticleCallBack* cb = mEmitter->getParticleCallBackPtr();
        if (cb == &JPTracePCB4 || cb == dPa_control_c::getParticleTracePCB()) {
            mEmitter->setParticleCallBackPtr(NULL);
        }
    }

    mEmitter->becomeInvalidEmitter();
    mEmitter->quitImmortalEmitter();
    mId = 0;
}

dPa_control_c::level_c::level_c() {
    mID = 0;
    mFreeNo = 0;

    for (int i = 0; i < 0x100; i++) {
        mTable[i] = NULL;
    }
}

void dPa_control_c::level_c::execute(dPa_control_c::level_c::emitter_c* i_emitter) {
    if (!i_emitter->isActive()) {
        if (i_emitter->isEventMove() || !dComIfGp_event_runCheck()) {
            i_emitter->getEmitter()->playCalcEmitter();
            cutTable(i_emitter);
            mFreeNo = ((i_emitter - mEmitter) / sizeof(emitter_c));
            JUT_ASSERT(2110, mFreeNo < EMITTER_MAX);
        } else {
            i_emitter->getEmitter()->stopCalcEmitter();
        }
    } else {
        i_emitter->offActive();
    }
}

void dPa_control_c::level_c::execute() {
    #if PLATFORM_WII || VERSION == VERSION_SHIELD_DEBUG
    JUT_ASSERT(2134, dComIfG_inf_c::baseCsr_c::getNavi() != NULL);
    u32 naviParticleId = dComIfG_inf_c::baseCsr_c::getNavi()->getParticleId();
    u32 blurID = mDoGph_gInf_c::csr_c::getBlurID();
    #endif
    emitter_c* emitter = mEmitter;
    
    for (int i = 0; i < EMITTER_MAX; i++) {
        u32 id = emitter->getId();
        if (id != 0) {
            #if PLATFORM_WII || VERSION == VERSION_SHIELD_DEBUG
            if (id != naviParticleId && id != blurID)
            #endif
            execute(emitter);
        }
        emitter++;
    }
}

void dPa_control_c::level_c::cleanup() {
    emitter_c* emitter = mEmitter;
    
    for (int i = 0; i < EMITTER_MAX; i++) {
        if (emitter->getId() != 0) {
            emitter->clearStatus();
            cutTable(emitter);
            mFreeNo = i;
        }
        emitter++;
    }
}

dPa_control_c::level_c::emitter_c* dPa_control_c::level_c::get(u32 i_id) {
    if (i_id == 0) {
        return NULL;
    }

    u8 idx = i_id;
    emitter_c* emitter = mTable[idx];
    while (emitter != NULL) {
        if (i_id == emitter->getId()) {
            return emitter;
        }
        emitter = emitter->getNext();
    }

    return NULL;
}

void dPa_control_c::level_c::forceOnEventMove(u32 i_id) {
    emitter_c* emitter = get(i_id);

    if (emitter != NULL) {
        emitter->onEventMove();
    }
}

void dPa_control_c::level_c::allForceOnEventMove() {
    emitter_c* emitter = mEmitter;

    for (int i = 0; i < EMITTER_MAX; i++, emitter++) {
        if (emitter->getId() != 0) {
            emitter->onEventMove();
        }
    }
}

JPABaseEmitter* dPa_control_c::level_c::getEmitter(u32 i_id) {
    emitter_c* emitter = get(i_id);
    
    if (emitter == NULL) {
        return NULL;
    }

    return emitter->getEmitter();
}

u32 dPa_control_c::level_c::entry(u16 i_name, JPABaseEmitter* i_emitter, dPa_levelEcallBack* i_callback) {
    JUT_ASSERT(2261, i_emitter != NULL);

    for (int i = 0; i < EMITTER_MAX; i++) {
        if (mEmitter[mFreeNo].getId() == 0) {
            if ((mID = mID + 1) == 0) {
                mID++;
            }

            mEmitter[mFreeNo].entry(mID, i_name, i_emitter, i_callback);
            addTable(&mEmitter[mFreeNo]);
            return mID;
        }

        mFreeNo = (mFreeNo + 1) % EMITTER_MAX;
    }

    #if DEBUG
    BOOL isDebugPadConnect = mDoCPd_c::isConnect(PAD_3);
    if (isDebugPadConnect) {
        JUT_WARN(2284, "%s", "Level Emitter Max Over !!\n");
    }
    #endif

    i_emitter->becomeInvalidEmitter();
    i_emitter->quitImmortalEmitter();
    return 0;
}

void dPa_control_c::level_c::addTable(dPa_control_c::level_c::emitter_c* i_emitter) {
    u32 id = i_emitter->getId() & 0xFF;

    if (mTable[id] == NULL) {
        mTable[id] = i_emitter;
        return;
    }

    mTable[id]->setPre(i_emitter);
    i_emitter->setNext(mTable[id]);
    mTable[id] = i_emitter;
}

void dPa_control_c::level_c::cutTable(dPa_control_c::level_c::emitter_c* i_emitter) {
    emitter_c* pre = i_emitter->getPre();
    emitter_c* next = i_emitter->getNext();

    if (pre == NULL) {
        u8 id = i_emitter->getId();
        mTable[id] = next;
    } else {
        pre->setNext(next);
    }

    if (next != NULL) {
        next->setPre(pre);
    }

    i_emitter->cleanup();
}

dPa_selectTexEcallBack dPa_control_c::mTsubo[] = {
    dPa_selectTexEcallBack(0),
    dPa_selectTexEcallBack(1),
    dPa_selectTexEcallBack(2),
    dPa_selectTexEcallBack(3),
    dPa_selectTexEcallBack(4),
    dPa_selectTexEcallBack(5),
    dPa_selectTexEcallBack(6),
    dPa_selectTexEcallBack(7),
};

static GXColor l_lifeBallColor[3] = {
    {0xEB, 0x20, 0x78, 0xFF},
    {0x20, 0xF1, 0x9B, 0xFF},
    {0xEB, 0xD7, 0x2F, 0xFF},
};

dPa_setColorEcallBack dPa_control_c::mLifeBall[3] = {
    dPa_setColorEcallBack(l_lifeBallColor[0]),
    dPa_setColorEcallBack(l_lifeBallColor[1]),
    dPa_setColorEcallBack(l_lifeBallColor[2]),
};

JPAEmitterManager* dPa_control_c::mEmitterMng;

dPa_wbPcallBack_c dPa_control_c::mWaterBubblePcallBack;

dPa_fsenthPcallBack dPa_control_c::mFsenthPcallBack;

dPa_light8EcallBack dPa_control_c::mLight8EcallBack;

dPa_light8PcallBack dPa_control_c::mLight8PcallBack;

dPa_gen_b_light8EcallBack dPa_control_c::m_b_Light8EcallBack;

dPa_gen_b_light8PcallBack dPa_control_c::m_b_Light8PcallBack;

dPa_gen_d_light8EcallBack dPa_control_c::m_d_Light8EcallBack;

dPa_gen_d_light8PcallBack dPa_control_c::m_d_Light8PcallBack;

u8 dPa_control_c::mStatus;

Mtx dPa_control_c::mWindViewMatrix;

dPa_particleTracePcallBack_c dPa_control_c::mParticleTracePCB;

dPa_control_c::dPa_control_c() {
#if DEBUG
    size_t heapSize = 0x1f0800;
#else
    size_t heapSize = 0x96000;
#endif
    m_resHeap = JKRCreateExpHeap(heapSize, mDoExt_getArchiveHeap(), false);
    JUT_ASSERT(2426, m_resHeap != NULL);
    mHeap = NULL;
    mSceneHeap = NULL;
    mSceneNo = 0xFF;
    mEmitterMng = NULL;
    mSimpleNum = 0;
    mCommonResMng = NULL;
    mSceneResMng = NULL;
    m_sceneRes = NULL;

    cMtx_identity(mWindViewMatrix);

#if DEBUG
    mSceneCount = 0;
#endif
}

u8 dPa_control_c::getRM_ID(u16 i_id) {
    return (i_id & 0x8000) == 0 ? FALSE : TRUE;
}

void dPa_control_c::createCommon(void const* i_res) {
#if DEBUG
    s32 heapSize = m_resHeap->getSize((void*)i_res);
    // "permanent particle resource size"
    OS_REPORT("常駐パーティクルリソースサイズ<%d>\n", heapSize);
#endif
    mHeap = mDoExt_createSolidHeapFromSystem(0, 0);
    JUT_ASSERT(2518, mHeap != NULL);

    mCommonResMng = new (mHeap, 0) JPAResourceManager(i_res, mHeap);
    JUT_ASSERT(2521, mCommonResMng != NULL);

    mCommonResMng->swapTexture(mDoGph_gInf_c::getFrameBufferTimg(), "dummy");
    mEmitterMng = new (mHeap, 0) JPAEmitterManager(3000, 250, mHeap, 19, 2);
    JUT_ASSERT(2531, mEmitterMng != NULL);
    mEmitterMng->entryResourceManager(mCommonResMng, 0);

    JKRHeap* prevHeap = mDoExt_setCurrentHeap(mHeap);
    for (u16 i = 0; i < 5; i++) {
        u16 id = dPa_name::j_o_id[i];
        if (mCommonResMng->checkUserIndexDuplication(id)) {
            u32 userwork = mCommonResMng->getResUserWork(id);
            u8 group_id = 0;
            dPa_group_id_change(&userwork, &group_id);
            newSimple(id, group_id, &userwork);
        }
    }

    field_0x1a = mSimpleNum;
    mDoExt_setCurrentHeap(prevHeap);
    u32 memory = mDoExt_adjustSolidHeap(mHeap);
    OS_REPORT("-------<Common Particle Memory> %d\n", memory);
}

void dPa_control_c::createRoomScene() {
    mSceneHeap = mDoExt_createSolidHeapFromGame(0, 0);
    JUT_ASSERT(2573, mSceneHeap != NULL);

    mSceneResMng = new (mSceneHeap, 0) JPAResourceManager(m_sceneRes, mSceneHeap);
    JUT_ASSERT(2576, mSceneResMng != NULL);
    mSceneResMng->swapTexture(mDoGph_gInf_c::getFrameBufferTimg(), "dummy");
    mEmitterMng->entryResourceManager(mSceneResMng, 1);

    JKRHeap* prevHeap = mDoExt_setCurrentHeap(mSceneHeap);
    for (u16 i = 0; i < 14; i++) {
        u16 id = dPa_name::s_o_id[i];
        if (mSceneResMng->checkUserIndexDuplication(id)) {
            u32 userwork = mSceneResMng->getResUserWork(id);
            u8 group_id = 0;
            dPa_group_id_change(&userwork, &group_id);
            newSimple(id, group_id, &userwork);
        }
    }

    mDoExt_setCurrentHeap(prevHeap);
    u32 memory = mDoExt_adjustSolidHeap(mSceneHeap);
    OS_REPORT("-------<Scene Particle Memory> %d\n", memory);
}

bool dPa_control_c::readScene(u8 i_sceneNo, mDoDvdThd_toMainRam_c** i_ppCommand) {
    if (i_sceneNo == 0xFF || i_sceneNo == mSceneNo) {
        return 0;
    }

    if (m_sceneRes) {
        JUT_ASSERT(2641, !(--mSceneCount));
        JKRFree(m_sceneRes);
        m_sceneRes = NULL;
    }

    JUT_ASSERT(2647, !mSceneCount++);
    mSceneNo = i_sceneNo;

    static char jpcName[32];
    sprintf(jpcName, "/res/Particle/Pscene%03d.jpc", i_sceneNo);
    *i_ppCommand = mDoDvdThd_toMainRam_c::create(jpcName, 0, m_resHeap);
    return 1;
}

void dPa_control_c::createScene(void const* i_res) {
    for (int i = 0; i < field_0x1a; i++) {
        mSimple[i].createEmitter(mEmitterMng);
    }

    if (i_res != NULL) {
        m_sceneRes = (void*)i_res;
#if DEBUG
        s32 resHeapSize = m_resHeap->getSize(m_sceneRes);
        // "Scene-dependent particle resource size"
        OS_REPORT("シーン依存パーティクルリソースサイズ<%d>\n", resHeapSize);
#endif
    }

    if (m_sceneRes != NULL) {
        createRoomScene();
    }

    dPa_modelEcallBack::create(0x80);
}

bool dPa_control_c::removeRoomScene(bool param_0) {
    if (mSceneHeap == NULL) {
        return false;
    }

    mEmitterMng->clearResourceManager(true);
    mDoExt_destroySolidHeap(mSceneHeap);
    mSceneHeap = NULL;
    mSceneResMng = NULL;
    mSimpleNum = field_0x1a;

    if (param_0) {
        JUT_ASSERT(2710, !(--mSceneCount));
        JKRFree(m_sceneRes);
        m_sceneRes = NULL;
        mSceneNo = 0xff;
    }

    return true;
}

void dPa_control_c::removeScene(bool param_0) {
    mLevel.cleanup();
    removeRoomScene(param_0);

    for (int i = 0; i < field_0x1a; i++) {
        mSimple[i].removeEmitter();
    }

    mEmitterMng->forceDeleteAllEmitter();
    dPa_modelEcallBack::remove();

    if (getEmitterNum()) {
        OS_REPORT("\x1b[43;30m常駐エミッター開放してない！！");
    }
}

void dPa_control_c::cleanup() {
    mLevel.cleanup();
}

void dPa_control_c::calc3D() {
    if (isStatus(2)) {
        offStatus(2);
    } else {
        for (u8 i = dPa_GROUP_NORMAL_e; i <= dPa_GROUP_FOG_SCREEN_e; i++) {
            mEmitterMng->calc(i);
        }
        mLevel.execute();
    }
}

void dPa_control_c::calc2D() {
    for (u8 i = dPa_GROUP_2D_GAME_e; i <= dPa_GROUP_2D_BACK_e; i++) {
        mEmitterMng->calc(i);
    }
}

void dPa_control_c::calcMenu() {
    if (mEmitterMng != NULL) {
        for (u8 i = dPa_GROUP_2D_MENU_FORE_e; i <= dPa_GROUP_2D_MENU_BACK_e; i++) {
            mEmitterMng->calc(i);
        }

        #if PLATFORM_WII || VERSION == VERSION_SHIELD_DEBUG
        dComIfG_inf_c::baseCsr_c::particleExecute();
        mDoGph_gInf_c::csr_c::particleExecute();
        #endif
    }
}

void dPa_control_c::draw(JPADrawInfo* i_drawinfo, u8 i_groupID) {
    if (mEmitterMng != NULL) {
        j3dSys.reinitGX();
        dKy_setLight_again();

        if (i_groupID >= dPa_GROUP_FOG_PRI0_A_e && i_groupID <= dPa_GROUP_FOG_PRI4_e) {
            dKy_GxFog_set();
        }

        mEmitterMng->draw(i_drawinfo, i_groupID);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetNumIndStages(0);
        GXSetClipMode(GX_CLIP_ENABLE);
    }
}

void dPa_control_c::setHitMark(u16 i_type, fopAc_ac_c* i_actor, cXyz const* i_pos,
                               csXyz const* i_angle, cXyz const* i_scale, u32 param_6) {
    cXyz const* pPos = i_pos;
    csXyz const* pAngle = i_angle;
    cXyz cStack_34;
    csXyz cStack_78;

    if (i_actor != NULL) {
        if (fopAcM_CheckStatus(i_actor, fopAcStts_UNK_0x40000000_e)) {
            return;
        }

        fopAcM_OnStatus(i_actor, fopAcStts_UNK_0x40000000_e);

        if (fopAcM_GetJntCol(i_actor) != NULL) {
            if (fopAcM_GetJntCol(i_actor)->getHitmarkPosAndAngle(i_pos, i_angle, &cStack_34, &cStack_78, i_type == 6) >= 0)
            {
                pPos = &cStack_34;
                pAngle = &cStack_78;
            }
        }
    }

    if (i_type == 3) {
        dComIfGp_particle_set(ID_ZI_J_HITCR_A, pPos, pAngle, i_scale);
        dComIfGp_particle_set(ID_ZI_J_HITCR_B, pPos, NULL, i_scale);
        dComIfGp_particle_set(ID_ZI_J_HITCR_C, pPos, NULL, i_scale);

        if ((param_6 & 2) != 0 && i_actor != NULL && fopAcM_GetGroup(i_actor) == fopAc_ENEMY_e) {
            dComIfGp_particle_set(ID_ZI_J_HITCR_D, pPos, NULL, i_scale);
        }

        dComIfGp_particle_set(ID_ZI_J_HITCR_IND, pPos, NULL, i_scale);
        dKy_SordFlush_set(*pPos, 1);
    } else if (i_type == 2 || i_type == 5 || i_type == 9 || i_type == 8 || i_type == 6) {
        dComIfGp_particle_set(ID_ZI_J_HITNG_A, pPos, pAngle, i_scale);
        dComIfGp_particle_set(ID_ZI_J_HITNG_B, pPos, NULL, i_scale);

        if (i_type != 9) {
            dKy_SordFlush_set(*pPos, 0);
        }
    } else if (i_type == 7) {
        cXyz new_scale;
        if (i_scale != NULL) {
            new_scale = *i_scale * 0.5f;
        } else {
            new_scale.set(0.5f, 0.5f, 0.5f);
        }

        dComIfGp_particle_set(ID_ZI_J_HITOK_A, pPos, pAngle, &new_scale);
        dComIfGp_particle_set(ID_ZI_J_HITOK_B, pPos, NULL, &new_scale);
        dComIfGp_particle_set(ID_ZI_J_HITOK_C, pPos, NULL, &new_scale);

        if ((param_6 & 2) != 0 && i_actor != NULL && fopAcM_GetGroup(i_actor) == fopAc_ENEMY_e) {
            dComIfGp_particle_set(ID_ZI_J_HITOK_D, pPos, NULL, &new_scale);
        }
    } else if (i_type == 1 || i_type == 4) {
        dComIfGp_particle_set(ID_ZI_J_HITOK_A, pPos, pAngle, i_scale);
        dComIfGp_particle_set(ID_ZI_J_HITOK_B, pPos, NULL, i_scale);
        dComIfGp_particle_set(ID_ZI_J_HITOK_C, pPos, NULL, i_scale);

        if ((param_6 & 2) != 0 && i_actor != NULL && fopAcM_GetGroup(i_actor) == fopAc_ENEMY_e) {
            dComIfGp_particle_set(ID_ZI_J_HITOK_D, pPos, NULL, i_scale);
        }

        dKy_SordFlush_set(*pPos, 1);
    }
}

void dPa_control_c::setWaterRipple(u32* o_emitterId, cBgS_PolyInfo& i_polyinfo, cXyz const* param_2,
                                   f32 param_3, dKy_tevstr_c const* i_tevstr,
                                   cXyz const* param_5, s8 param_6) {
    f32 rate = 0.05f + 0.15f * (0.1f * param_3);
    if (rate > 1.0f) {
        rate = 1.0f;
    }

    csXyz poly_angle;
    cM3dGPla tri;
    if (dComIfG_Bgsp().GetTriPla(i_polyinfo, &tri)) {
        poly_angle.x = cM_atan2s(tri.mNormal.absXZ(), tri.mNormal.y);
        poly_angle.y = tri.mNormal.atan2sX_Z();
        poly_angle.z = 0;
    }

    static u16 const particleID[2] = {ID_ZI_J_HAMON_IND, ID_ZI_J_HAMON_A};
    for (int i = 0; i < 2; i++, o_emitterId++) {
        *o_emitterId = dComIfGp_particle_setPolyColor(
            *o_emitterId, particleID[i], i_polyinfo, param_2, i_tevstr,
            &poly_angle, param_5, 0, 0, param_6, 0);
        JPABaseEmitter* emitter = getEmitter(*o_emitterId);
        if (emitter != NULL) {
            emitter->setRate(rate);
        }
    }
}

JPABaseEmitter* dPa_control_c::set(u8 i_groupID, u16 i_resID, cXyz const* i_pos,
                                   dKy_tevstr_c const* i_tevstr, csXyz const* i_rotation,
                                   cXyz const* i_scale, u8 i_alpha, dPa_levelEcallBack* i_callback,
                                   s8 param_8, GXColor const* i_prmColor, GXColor const* i_envColor,
                                   cXyz const* i_particleScale, f32 i_ratio) {
    u8 rm_id = getRM_ID(i_resID);
    JPAResourceManager* rm = mEmitterMng->getResourceManager(rm_id);
    if (rm == NULL) {
        return NULL;
    }

    u32 userwork = rm->getResUserWork(i_resID);
    f32 ratio = i_ratio;
    if (i_tevstr != NULL && i_tevstr->Material_use_fg != 0x7c) {
        return NULL;
    }

    dPa_group_id_change(&userwork, &i_groupID);
    JGeometry::TVec3<f32> pos(i_pos->x, i_pos->y, i_pos->z);
    JPABaseEmitter* emitter = mEmitterMng->createSimpleEmitterID(
        pos, i_resID, i_groupID,
        rm_id, NULL, NULL
    );

    #if DEBUG
    g_envHIO.mOther.addSetEmitterID(i_resID);
    #endif

    if (emitter == NULL) {
        #if DEBUG
        g_envHIO.mOther.field_0x4e = 1;
        #endif
        return NULL;
    }

    if (i_rotation != NULL) {
        JGeometry::TVec3<s16> rot(i_rotation->x, i_rotation->y, i_rotation->z);
        emitter->setGlobalRotation(rot);
    }

    if (i_scale != NULL) {
        JGeometry::TVec3<f32> scale(i_scale->x, i_scale->y, i_scale->z);
        emitter->setGlobalScale(scale);
    }

    #if DEBUG
    if ((userwork & 0xFF000000) == 0xFF000000) {
        JGeometry::TVec3<f32> scale;
        emitter->getGlobalParticleScale(scale);
        scale.x *= mDoGph_gInf_c::getScale();
        emitter->setGlobalScale(scale);
    }
    #endif

    emitter->setGlobalAlpha(i_alpha);

    if (i_callback != NULL) {
        emitter->setEmitterCallBackPtr(i_callback);
        i_callback->setup(emitter, i_pos, i_rotation, param_8);
    }

    if ((userwork & 0x100) != 0) {
        emitter->setParticleCallBackPtr(getFsenthPcallBack());
    }

    if ((userwork & 0x800) != 0) {
        emitter->setEmitterCallBackPtr(getGen_d_Light8EcallBack());
        if ((userwork & 0x20) != 0) {
            getGen_d_Light8EcallBack()->setup(emitter, i_pos, i_rotation, 0);
        } else {
            getGen_d_Light8EcallBack()->setup(emitter, i_pos, i_rotation, 1);
        }
    } else if ((userwork & 0x400) != 0) {
        emitter->setEmitterCallBackPtr(getGen_b_Light8EcallBack());
        if ((userwork & 0x20) != 0) {
            getGen_b_Light8EcallBack()->setup(emitter, i_pos, i_rotation, 0);
        } else {
            getGen_b_Light8EcallBack()->setup(emitter, i_pos, i_rotation, 1);
        }
    } else {
        if ((userwork & 0xef0000) >> 0x10 < 100) {
            ratio = ((userwork & 0xef0000) >> 0x10) / 99.0f;
        }

        if ((userwork & 0x20) != 0) {
            GXColor envcolor;
            GXColor prmcolor;
            GXColor local_b8 = {0xff, 0xff, 0xff, 0xff};
            GXColor local_bc = {0xff, 0xff, 0xff, 0xff};
            if (i_envColor != NULL) {
                local_b8 = *i_envColor;
            }

            if (i_prmColor != NULL) {
                local_bc = *i_prmColor;
            }

            dKy_ParticleColor_get_actor((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &envcolor,
                                        &prmcolor, &local_b8, &local_bc, ratio);
            emitter->setGlobalEnvColor(envcolor.r, envcolor.g, envcolor.b);
            emitter->setGlobalPrmColor(prmcolor.r, prmcolor.g, prmcolor.b);
        } else if ((userwork & 0x40) != 0) {
            GXColor envcolor;
            GXColor prmcolor;
            GXColor local_c8 = {0xff, 0xff, 0xff, 0xff};
            GXColor local_cc = {0xff, 0xff, 0xff, 0xff};
            f32 fVar1 = 0.0f;
            if (i_envColor != NULL) {
                local_c8 = *i_envColor;
            }

            if (i_prmColor != NULL) {
                local_cc = *i_prmColor;
            }

            dKy_ParticleColor_get_bg((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &envcolor,
                                    &prmcolor, &local_c8, &local_cc, ratio);
            f32 var_f30 = g_env_light.bg_light_influence + (1.0f - g_env_light.bg_light_influence) * ratio;
            envcolor = dKy_light_influence_col(&envcolor, var_f30);
            prmcolor = dKy_light_influence_col(&prmcolor, var_f30);
            emitter->setGlobalEnvColor(envcolor.r, envcolor.g, envcolor.b);
            emitter->setGlobalPrmColor(prmcolor.r, prmcolor.g, prmcolor.b);
        } else {
            if (i_prmColor != NULL) {
                emitter->setGlobalPrmColor(i_prmColor->r, i_prmColor->g, i_prmColor->b);
            }

            if (i_envColor != NULL) {
                emitter->setGlobalEnvColor(i_envColor->r, i_envColor->g, i_envColor->b);
            }
        }
    }

    if (i_particleScale != NULL) {
        JGeometry::TVec3<f32> aTStack_9c(i_particleScale->x, i_particleScale->y, i_particleScale->z);
        emitter->setGlobalParticleScale(aTStack_9c);
    }

    return emitter;
}

s32 dPa_control_c::getPolyColor(cBgS_PolyInfo& i_polyinfo, int param_1, GXColor* o_prmColor,
                                GXColor* o_envColor, u8* o_alpha, f32* o_ratio) {
    if (!dComIfG_Bgsp().ChkPolySafe(i_polyinfo)) {
        return 0;
    }

    if (param_1 == 0) {
        dKy_pol_eff_prim_get(&i_polyinfo, o_prmColor);
        dKy_pol_eff_env_get(&i_polyinfo, o_envColor);
        *o_alpha = dKy_pol_eff_alpha_get(&i_polyinfo);
        *o_ratio = dKy_pol_eff_ratio_get(&i_polyinfo);
    } else {
        dKy_pol_eff2_prim_get(&i_polyinfo, o_prmColor);
        dKy_pol_eff2_env_get(&i_polyinfo, o_envColor);
        *o_alpha = dKy_pol_eff2_alpha_get(&i_polyinfo);
        *o_ratio = dKy_pol_eff2_ratio_get(&i_polyinfo);
    }

    return 1;
}

JPABaseEmitter* dPa_control_c::setPoly(u16 i_resID, cBgS_PolyInfo& i_polyinfo, cXyz const* i_pos,
                                       dKy_tevstr_c const* i_tevstr, csXyz const* i_rotation,
                                       cXyz const* i_scale, int param_6, dPa_levelEcallBack* i_callback,
                                       s8 param_8, cXyz const* i_particleScale) {
    u8 alpha;
    f32 ratio;
    GXColor prmcolor;
    GXColor envcolor;

    if (!getPolyColor(i_polyinfo, param_6, &prmcolor,
                      &envcolor, &alpha, &ratio))
    {
        return NULL;
    }

    return setNormal(i_resID, i_pos, i_tevstr, i_rotation, i_scale, alpha,
                     i_callback, param_8, &prmcolor, &envcolor, i_particleScale, ratio);
}

void dummy3() {
    ((dPa_control_c*)NULL)->levelExecute(0);
}

bool dPa_control_c::newSimple(u16 i_resID, u8 i_groupID, u32* i_userwork) {
    if (mSimpleNum >= ARRAY_SIZE(mSimple)) {
        OSReport("\x1B[43;30m１エミッター登録数オーバー！！\n");
        return false;
    }

    JPABaseEmitter* emitter = mSimple[mSimpleNum].create(mEmitterMng, i_resID, i_groupID);
    if (emitter == NULL) {
        return false;
    }

    mSimpleNum++;
    return true;
}

u32 dPa_control_c::setSimple(u16 i_resID, cXyz const* i_pos, dKy_tevstr_c const* i_tevstr,
                             u8 i_prmAlpha, GXColor const& i_prmColor, GXColor const& i_envColor,
                             int i_envAlpha, f32 i_ratio) {
    dPa_simpleEcallBack* cb = getSimple(i_resID);
    if (cb == NULL) {
        JUT_WARN(3443, "One Emitter Error !! <%s>\n", dPa_name::getName(i_resID));
        return 0;
    }

    return cb->set(i_pos, i_tevstr, i_prmAlpha, i_prmColor, i_envColor, i_envAlpha, i_ratio);
}

dPa_simpleEcallBack* dPa_control_c::getSimple(u16 i_resID) {
    dPa_simpleEcallBack* cb = mSimple;
    for (int i = 0; i < mSimpleNum; i++) {
        if (i_resID == cb->getID()) {
            return cb;
        }
        cb++;
    }

    return NULL;
}

static void dPa_kankyocolor_set(f32 i_ratio, JPABaseEmitter* i_emitter,
                                dKy_tevstr_c const* i_tevstr, u32 i_userwork, cXyz const* i_pos,
                                GXColor const* i_prmColor, GXColor const* i_envColor) {
    f32 fVar1 = i_ratio;
    if ((i_userwork & 0xef0000) >> 0x10 < 100) {
        fVar1 = ((i_userwork & 0xef0000) >> 0x10) / 99.0f;
    }

    if ((i_userwork & 0x20) != 0) {
        GXColor local_60;
        GXColor local_64;
        GXColor local_68 = {0xff, 0xff, 0xff, 0xff};
        GXColor local_6c = {0xff, 0xff, 0xff, 0xff};
        if (i_envColor != NULL) {
            local_68 = *i_envColor;
        }
        if (i_prmColor != NULL) {
            local_6c = *i_prmColor;
        }
        dKy_ParticleColor_get_actor((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &local_60, &local_64,
                                              &local_68, &local_6c, fVar1);
        i_emitter->setGlobalEnvColor(local_60.r, local_60.g, local_60.b);
        i_emitter->setGlobalPrmColor(local_64.r, local_64.g, local_64.b);
    } else if ((i_userwork & 0x40) != 0) {
        GXColor local_70;
        GXColor local_74;
        GXColor local_78 = {0xff, 0xff, 0xff, 0xff};
        GXColor local_7c = {0xff, 0xff, 0xff, 0xff};
        if (i_envColor != NULL) {
            local_78 = *i_envColor;
        }
        if (i_prmColor != NULL) {
            local_7c = *i_prmColor;
        }
        dKy_ParticleColor_get_bg((cXyz*)i_pos, (dKy_tevstr_c*)i_tevstr, &local_70, &local_74,
                                &local_78, &local_7c, fVar1);
        f32 var_f30 = g_env_light.bg_light_influence + (1.0f - g_env_light.bg_light_influence) * fVar1;
        local_70 = dKy_light_influence_col(&local_70, var_f30);
        local_74 = dKy_light_influence_col(&local_74, var_f30);
        i_emitter->setGlobalEnvColor(local_70.r, local_70.g, local_70.b);
        i_emitter->setGlobalPrmColor(local_74.r, local_74.g, local_74.b);
    }
}

u32 dPa_control_c::set(u32 i_emitterID, u8 i_groupID, u16 i_resID, cXyz const* i_pos,
                       dKy_tevstr_c const* i_tevstr, csXyz const* i_rotation, cXyz const* i_scale,
                       u8 i_alpha, dPa_levelEcallBack* i_callback, s8 param_9, GXColor const* i_prmColor,
                       GXColor const* i_envColor, cXyz const* i_particleScale, f32 i_ratio) {
    level_c::emitter_c* emitter = mLevel.get(i_emitterID);
    u8 rm_id = getRM_ID(i_resID);
    JPAResourceManager* rm = mEmitterMng->getResourceManager(rm_id);
    u32 userwork = rm->getResUserWork(i_resID);

    if (emitter != NULL) {
        if (i_resID == emitter->getNameId()) {
            emitter->onActive();
            JPABaseEmitter* base_emitter = emitter->getEmitter();
            base_emitter->playCalcEmitter();

            if (emitter->getCallback() == NULL) {
                base_emitter->setGlobalTranslation(i_pos->x, i_pos->y, i_pos->z);
                if (i_rotation != NULL) {
                    JGeometry::TVec3<s16> rot(i_rotation->x, i_rotation->y, i_rotation->z);
                    base_emitter->setGlobalRotation(rot);
                }
            }

            if (base_emitter->checkStatus(JPAEmtrStts_StopEmit)) {
                base_emitter->playCreateParticle();
            }

            dPa_kankyocolor_set(i_ratio, base_emitter, i_tevstr, userwork, i_pos, i_prmColor, i_envColor);
            return emitter->getId();
        }
    
        mLevel.cutTable(emitter);
    }

    if (i_callback != NULL) {
        i_callback->cleanup();
    }

    JPABaseEmitter* new_emitter = set(i_groupID, i_resID, i_pos, i_tevstr, i_rotation, i_scale, i_alpha,
                                      i_callback, param_9, i_prmColor, i_envColor, i_particleScale, i_ratio);
    if (new_emitter == NULL) {
        return 0;
    } 
    
    return mLevel.entry(i_resID, new_emitter, i_callback);
}

u32 dPa_control_c::setPoly(u32 i_emitterID, u16 i_resID, cBgS_PolyInfo& i_polyinfo,
                           cXyz const* i_pos, dKy_tevstr_c const* i_tevstr,
                           csXyz const* i_rotation, cXyz const* i_scale, int param_7,
                           dPa_levelEcallBack* i_callback, s8 param_9, cXyz const* i_particleScale) {
    f32 ratio;
    GXColor prmcolor;
    GXColor envcolor;
    u8 alpha;
    if (!getPolyColor(i_polyinfo, param_7, &prmcolor,
                      &envcolor, &alpha, &ratio))
    {
        return 0;
    }

    return setNormal(i_emitterID, i_resID, i_pos, i_tevstr, i_rotation, i_scale,
                     alpha, i_callback, param_9, &prmcolor, &envcolor, i_particleScale, ratio);
}

u32 dPa_control_c::setStopContinue(u32 i_emitterID) {
    level_c::emitter_c* emitter = mLevel.get(i_emitterID);
    if (emitter != NULL) {
        emitter->onActive();
        emitter->getEmitter()->stopCreateParticle();
        return emitter->getId();
    }

    return 0;
}

u32 dPa_control_c::setSimpleFoot(u32 i_emitterID, u32* i_emitterID2, cBgS_PolyInfo& i_polyinfo,
                                 cXyz const* i_pos, dKy_tevstr_c const* i_tevstr, int param_5,
                                 csXyz const* i_rotation, cXyz const* i_scale,
                                 dPa_levelEcallBack* i_callback, s8 param_9,
                                 cXyz const* i_particlescale) {
    f32 ratio;
    u8 alpha;
    GXColor prmcolor;
    GXColor envcolor;
    if (getPolyColor(i_polyinfo, 0, &prmcolor, &envcolor, &alpha, &ratio) == 0)
    {
        return 0;
    }

    u8 effType = dKy_pol_efftype_get(&i_polyinfo);
    if (effType >= 6) {
        return 0;
    }

    static u16 effectIDTable[6][2] = {
        {ID_ZI_J_DASHSMOKE_A, ID_ZI_J_DOWNSMOKE_A},
        {ID_ZI_J_DASHKUSA_A, ID_ZI_J_DOWNKUSA_A},
        {ID_ZI_J_DASHWTRA_A, ID_ZI_J_DOWNWTRA_A},
        {dPa_RM(ID_ZI_S_DASHSAND_A), dPa_RM(ID_ZI_S_DOWNSAND_A)},
        {dPa_RM(ID_ZI_S_DASHSNOW_A), dPa_RM(ID_ZI_S_DOWNSNOW_A)},
        {dPa_RM(ID_ZI_S_DASHSMOKE_INWTR_A), dPa_RM(ID_ZI_S_DOWNSMOKE_INWTR_A)},
    };

    i_emitterID = setNormal(i_emitterID, effectIDTable[effType][param_5],
        i_pos, i_tevstr, i_rotation, i_scale, alpha, i_callback, param_9, &prmcolor,
        &envcolor, i_particlescale, ratio);

    u8 effType2 = dKy_pol_efftype2_get(&i_polyinfo);
    int polyAtt = dComIfG_Bgsp().GetPolyAtt0(i_polyinfo);

    if (effType2 < 6 && (polyAtt != 1 || polyAtt != 3)) {
        getPolyColor(i_polyinfo, 1, &prmcolor, &envcolor, &alpha, &ratio);
        *i_emitterID2 = setNormal(*i_emitterID2, effectIDTable[effType2][param_5],
            i_pos, i_tevstr, i_rotation, i_scale, alpha, i_callback, param_9, &prmcolor,
            &envcolor, i_particlescale, ratio);
    }

    return i_emitterID;
}

u16 dPa_control_c::setCommonPoly(u32* i_emitterID, cBgS_PolyInfo* i_polyinfo, cXyz const* param_2,
                                 cXyz const* param_3, dKy_tevstr_c const* i_tevstr, u32 param_5,
                                 u32 param_6, csXyz const* i_rotation, cXyz const* i_scale,
                                 s8 param_9) {
    static u16 ringID[6][4] = {
        {ID_ZI_J_DOWNSMOKE_A, 0xFFFF, 0xFFFF, 0xFFFF},
        {ID_ZI_J_DOWNKUSA_A, 0xFFFF, 0xFFFF, 0xFFFF},
        {ID_ZI_J_DASHWTRA_A, ID_ZI_J_DASHWTRA_B, ID_ZI_J_DASHWTRA_C, 0xFFFF},
        {dPa_RM(ID_ZI_S_DOWNSAND_A), 0xFFFF, 0xFFFF, 0xFFFF},
        {dPa_RM(ID_ZI_S_DOWNSNOW_A), dPa_RM(ID_ZI_S_DOWNSNOW_B), 0xFFFF, 0xFFFF},
        {dPa_RM(ID_ZI_S_DOWNSMOKE_INWTR_A), 0xFFFF, 0xFFFF, 0xFFFF},
    };

    static u16 normalID[6][4] = {
        {ID_ZI_J_DASHSMOKE_A, 0xFFFF, 0xFFFF, 0xFFFF},
        {ID_ZI_J_DASHKUSA_A, 0xFFFF, 0xFFFF, 0xFFFF},
        {ID_ZI_J_DOWNWTRA_A, ID_ZI_J_DOWNWTRA_B, ID_ZI_J_DOWNWTRA_C, ID_ZI_J_DOWNWTRA_D},
        {dPa_RM(ID_ZI_S_DASHSAND_A), 0xFFFF, 0xFFFF, 0xFFFF},
        {dPa_RM(ID_ZI_S_DASHSNOW_A), dPa_RM(ID_ZI_S_DASHSNOW_B), 0xFFFF, 0xFFFF},
        {dPa_RM(ID_ZI_S_DASHSMOKE_INWTR_A), 0xFFFF, 0xFFFF, 0xFFFF},
    };

    f32 ratio;
    GXColor prmcolor;
    GXColor envcolor;
    int j;
    int i;
    u8 bVar3;
    u16* effList;
    const cXyz* pos;
    u32* emitterID_p;
    u16 rt = 0;
    u8 alpha;

    if (dComIfG_Bgsp().ChkPolySafe(*i_polyinfo) == 0) {
        return rt;
    }

    int poly_att0 = dComIfG_Bgsp().GetPolyAtt0(*i_polyinfo);
    for (i = 0; i < 2; i++) {
        if (getPolyColor(*i_polyinfo, i, &prmcolor, &envcolor, &alpha, &ratio) == 0) {
            return 0xffff;
        }

        if ((param_6 & 0x80000000) != 0) {
            if (i == 1 && dKy_camera_water_in_status_check() && (poly_att0 == 1 || poly_att0 == 3)) {
                bVar3 = 5;
            } else {
                bVar3 = 6;
            }
        } else {
            if (i == 0) {
                bVar3 = dKy_pol_efftype_get(i_polyinfo);
            } else if (poly_att0 == 1 || poly_att0 == 3) {
                bVar3 = 6;
            } else {
                bVar3 = dKy_pol_efftype2_get(i_polyinfo);
            }
        }

        if (bVar3 >= 6 || (param_6 & (1 << bVar3)) != 0 ||
            (bVar3 == 2 && (param_6 & 0x10000) != 0 && i == 1))
        {
            rt |= (0xff << (i << 3));
        } else {
            rt |= (bVar3 << (i << 3));
            if (bVar3 == 2 && ((param_6 & 0x10000) != 0)) {
                effList = ringID[bVar3];
                pos = param_2;
            } else {
                if ((param_5 & (1 << bVar3)) != 0) {
                    effList = ringID[bVar3];
                    pos = param_3;
                } else {
                    effList = normalID[bVar3];
                    pos = param_3;
                }
            }

            emitterID_p = i_emitterID + 4*i;
            for (j = 0; j < 4; j++, emitterID_p++, effList++) {
                if (*effList == 0xffff) {
                    break;
                }
                *emitterID_p = setNormal(*emitterID_p, *effList, pos, i_tevstr, i_rotation, i_scale,
                                 alpha, NULL, param_9, &prmcolor, &envcolor, NULL, ratio);
                dComIfGp_particle_levelEmitterOnEventMove(*emitterID_p);
            }
        }
    }

    return rt;
}

void dPa_wbPcallBack_c::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    UNUSED(i_emitter);
    JGeometry::TVec3<f32> pos;
    i_particle->getGlobalPosition(&pos);

    cXyz wtchk_pos(pos.x, pos.y, pos.z);
    if (fopAcM_wt_c::waterCheck(&wtchk_pos) && wtchk_pos.y > fopAcM_wt_c::getWaterY()) {
        i_particle->setInvisibleParticleFlag();
        i_particle->setDeleteParticleFlag();
    }
}

void dPa_fsenthPcallBack::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    UNUSED(i_particle);
    dScnKy_env_light_c* envLight = dKy_getEnvlight();
    if (envLight->now_senses_effect == TRUE && envLight->senses_effect_strength > 0.0f) {
        i_emitter->setGlobalAlpha(255.0f * envLight->senses_effect_strength);
        i_emitter->playDrawParticle();
    } else {
        i_emitter->setGlobalAlpha(0);
        i_emitter->stopDrawParticle();
    }
}

void dPa_fsenthPcallBack::draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {}

void dPa_light8PcallBack::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {}

void dPa_gen_b_light8PcallBack::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {}

void dPa_gen_d_light8PcallBack::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {}

void dPa_light8PcallBack::draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    Mtx local_60;
    Mtx rot_mtx;
    Mtx auStack_c0;
    Mtx auStack_f0;
    JGeometry::TVec3<f32> global_pos;
    JGeometry::TVec3<f32> local_10c;
    JGeometry::TVec3<f32> local_118;
    JGeometry::TVec3<f32> local_124;
    JGeometry::TVec3<f32> global_scale;

    u8 globalAlpha = i_emitter->getGlobalAlpha();
    JGeometry::TVec3<f32> local_13c;
    JGeometry::TVec3<f32> local_148;
    JGeometry::TVec3<f32> local_154;
    JGeometry::TVec3<f32> local_160;
    JGeometry::TVec3<f32> local_16c;

    dPa_setWindPower(i_particle);
    MTXIdentity(local_60);
    MTXIdentity(rot_mtx);
    i_particle->getBaseAxis(&local_10c);
    i_particle->getLocalPosition(&local_118);

    if (local_118.isZero()) {
        local_118.set(0.0f, 1.0f, 0.0f);
    } else {
        local_118.normalize();
    }

    local_124.cross(local_10c, local_118);
    if (local_124.isZero()) {
        local_124.set(0.0f, 0.0f, 1.0f);
    } else {
        local_124.normalize();
    }

    local_10c.cross(local_118, local_124);
    local_10c.normalize();
    local_60[0][0] = local_10c.x;
    local_60[0][1] = local_118.x;
    local_60[0][2] = local_124.x;
    local_60[1][0] = local_10c.y;
    local_60[1][1] = local_118.y;
    local_60[1][2] = local_124.y;
    local_60[2][0] = local_10c.z;
    local_60[2][1] = local_118.z;
    local_60[2][2] = local_124.z;

    f32 fVar3 = (-90.0f / 16384.0f) * i_particle->getRotateAngle();
    if (fVar3) {
        Vec rot_axis = {1.0f, 1.0f, 1.0f};
        MTXRotAxisRad(rot_mtx, &rot_axis, (M_PI / 180.0f) * fVar3);
        MTXConcat(local_60, rot_mtx, local_60);
    }

    i_particle->getGlobalPosition(&global_pos);

    local_60[0][3] = global_pos.x;
    local_60[1][3] = global_pos.y;
    local_60[2][3] = global_pos.z;
    i_emitter->getGlobalParticleScale(global_scale);

    global_scale.x *= i_particle->getParticleScaleX();
    global_scale.y *= i_particle->getParticleScaleY();
    global_scale.x *= i_particle->getWidth(i_emitter);
    global_scale.y *= i_particle->getHeight(i_emitter);
    global_scale.x *= 10.0f;
    global_scale.y *= 10.0f;
    global_scale.z = 0.0f;
    MTXScale(auStack_f0, global_scale.x, global_scale.y, global_scale.z);
    MTXConcat(local_60, auStack_f0, local_60);
    MTXConcat(j3dSys.getViewMtx(), local_60, auStack_c0);
    GXLoadPosMtxImm(auStack_c0, 0);

    JGeometry::TVec3<f32> local_184;
    JGeometry::TVec3<f32> local_190;
    JGeometry::TVec3<f32> local_19c;
    JGeometry::TVec3<f32> local_1a8;
    local_184.set(1.0f, 2.0f, 0.0f);
    local_190.set(1.0f, 0.0f, 0.0f);
    local_19c.set(-1.0f, 0.0f, 0.0f);
    local_1a8.set(-1.0f, 2.0f, 0.0f);

    local_13c.x = 0.0f;
    local_13c.y = 1.0f;
    local_13c.z = 0.0f;
    local_148.x = 0.0f;
    local_148.y = 1.0f;
    local_148.z = 0.0f;
    local_154.x = 0.0f;
    local_154.y = 1.0f;
    local_154.z = 0.0f;
    local_160.x = 0.0f;
    local_160.y = 1.0f;
    local_160.z = 0.0f;
    local_16c.x = 0.0f;
    local_16c.y = 1.0f;
    local_16c.z = 0.0f;

    local_13c.normalize();
    local_148.normalize();
    local_154.normalize();
    local_160.normalize();
    local_16c.normalize();

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXNormal3f32(local_13c.x, local_13c.y, local_13c.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(0.5f, 0.5f);
    GXPosition3f32(local_184.x, local_184.y, local_184.z);
    GXNormal3f32(local_148.x, local_148.y, local_148.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(local_190.x, local_190.y, local_190.z);
    GXNormal3f32(local_154.x, local_154.y, local_154.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(local_19c.x, local_19c.y, local_19c.z);
    GXNormal3f32(local_160.x, local_160.y, local_160.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(local_1a8.x, local_1a8.y, local_1a8.z);
    GXNormal3f32(local_16c.x, local_16c.y, local_16c.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(local_184.x, local_184.y, local_184.z);
    GXNormal3f32(local_148.x, local_148.y, local_148.z);
    GXColor4u8(0xff, 0xff, 0xff, globalAlpha);
    GXTexCoord2f32(1.0f, 0.0f);
    GXEnd();

    i_particle->setInvisibleParticleFlag();
}

void dPa_gen_b_light8PcallBack::draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    Mtx local_80;
    JGeometry::TVec3<f32> local_8c;
    JGeometry::TVec3<f32> aTStack_98;
    JGeometry::TVec3<f32> aTStack_a4;
    JGeometry::TVec3<f32> aTStack_b0;
    JGeometry::TVec3<f32> local_bc;

    u8 uVar7 = i_emitter->getGlobalAlpha();
    JGeometry::TVec3<f32> local_c8;
    JGeometry::TVec3<f32> local_d4;
    JGeometry::TVec3<f32> local_e0;
    JGeometry::TVec3<f32> local_ec;
    JGeometry::TVec3<f32> local_f8;

    i_particle->getGlobalPosition(&local_8c);
    MTXMultVec(j3dSys.getViewMtx(), &local_8c, &local_8c);

    f32 dVar9 = JMASSin(i_particle->getRotateAngle());
    f32 dVar10 = JMASCos(i_particle->getRotateAngle());
    i_emitter->getGlobalParticleScale(&local_bc);

    f32 var_f29 = local_bc.x * i_particle->getWidth(i_emitter);
    f32 var_f28 = local_bc.y * i_particle->getHeight(i_emitter);
    local_80[0][0] = dVar10 * var_f29;
    local_80[0][1] = -dVar9 * var_f28;
    local_80[0][3] = local_8c.x;
    local_80[1][0] = dVar9 * var_f29;
    local_80[1][1] = dVar10 * var_f28;
    local_80[1][3] = local_8c.y;
    local_80[2][2] = 1.0f;
    local_80[2][3] = local_8c.z;
    local_80[0][2] = local_80[1][2] = local_80[2][0] = local_80[2][1] = 0.0f;

    GXLoadPosMtxImm(local_80, 0);
    GXLoadNrmMtxImm(local_80, 0);

    JGeometry::TVec3<f32> local_104;
    JGeometry::TVec3<f32> local_110;
    JGeometry::TVec3<f32> local_11c;
    JGeometry::TVec3<f32> local_128;

    local_104.set(12.5f, 12.5f, 0.0f);
    local_110.set(12.5f, -12.5f, 0.0f);
    local_11c.set(-12.5f, -12.5f, 0.0f);
    local_128.set(-12.5f, 12.5f, 0.0f);
    local_c8.x = 0.0f;
    local_c8.y = 0.0f;
    local_c8.z = 0.0f;
    local_d4.x = 1.0f;
    local_d4.y = 1.0f;
    local_d4.z = 0.0f;
    local_e0.x = 1.0f;
    local_e0.y = -1.0f;
    local_e0.z = 0.0f;
    local_ec.x = -1.0f;
    local_ec.y = -1.0f;
    local_ec.z = 0.0f;
    local_f8.x = -1.0f;
    local_f8.y = 1.0f;
    local_f8.z = 0.0f;

    local_c8.normalize();
    local_d4.normalize();
    local_e0.normalize();
    local_ec.normalize();
    local_f8.normalize();

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXNormal3f32(local_c8.x, local_c8.y, local_c8.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(0.5f, 0.5f);
    GXPosition3f32(local_104.x, local_104.y, local_104.z);
    GXNormal3f32(local_d4.x, local_d4.y, local_d4.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(local_110.x, local_110.y, local_110.z);
    GXNormal3f32(local_e0.x, local_e0.y, local_e0.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(local_11c.x, local_11c.y, local_11c.z);
    GXNormal3f32(local_ec.x, local_ec.y, local_ec.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(local_128.x, local_128.y, local_128.z);
    GXNormal3f32(local_f8.x, local_f8.y, local_f8.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(local_104.x, local_104.y, local_104.z);
    GXNormal3f32(local_d4.x, local_d4.y, local_d4.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar7);
    GXTexCoord2f32(1.0f, 0.0f);
    GXEnd();

    i_particle->setInvisibleParticleFlag();
}

void dPa_gen_d_light8PcallBack::draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    Mtx local_60;
    Mtx auStack_90;
    Mtx auStack_c0;
    Mtx auStack_f0;
    JGeometry::TVec3<f32> local_100;
    JGeometry::TVec3<f32> local_10c;
    JGeometry::TVec3<f32> local_118;
    JGeometry::TVec3<f32> local_124;
    JGeometry::TVec3<f32> local_130;

    u8 uVar6 = i_emitter->getGlobalAlpha();
    JGeometry::TVec3<f32> local_13c;
    JGeometry::TVec3<f32> local_148;
    JGeometry::TVec3<f32> local_154;
    JGeometry::TVec3<f32> local_160;
    JGeometry::TVec3<f32> local_16c;

    MTXIdentity(local_60);
    MTXIdentity(auStack_90);
    i_particle->getBaseAxis(local_10c);
    i_particle->getLocalPosition(&local_118);

    if (local_118.isZero()) {
        local_118.set(0.0f, 1.0f, 0.0f);
    } else {
        local_118.normalize();
    }

    local_124.cross(local_10c, local_118);

    if (local_124.isZero()) {
        local_124.set(0.0f, 0.0f, 1.0f);
    } else {
        local_124.normalize();
    }

    local_10c.cross(local_118, local_124);
    local_10c.normalize();
    local_60[0][0] = local_10c.x;
    local_60[0][1] = local_118.x;
    local_60[0][2] = local_124.x;
    local_60[1][0] = local_10c.y;
    local_60[1][1] = local_118.y;
    local_60[1][2] = local_124.y;
    local_60[2][0] = local_10c.z;
    local_60[2][1] = local_118.z;
    local_60[2][2] = local_124.z;

    f32 fVar3 = (-90.0f / 16384.0f) * i_particle->getRotateAngle();
    if (fVar3) {
        Vec rot_axis = {1.0f, 1.0f, 1.0f};
        MTXRotAxisRad(auStack_90, &rot_axis, (M_PI / 180.0f) * fVar3);
        MTXConcat(local_60, auStack_90, local_60);
    }

    i_particle->getGlobalPosition(&local_100);
    local_60[0][3] = local_100.x;
    local_60[1][3] = local_100.y;
    local_60[2][3] = local_100.z;

    i_emitter->getGlobalParticleScale(local_130);
    local_130.x *= i_particle->getWidth(i_emitter);
    local_130.y *= i_particle->getHeight(i_emitter);
    local_130.z = 0.0f;
    MTXScale(auStack_f0, local_130.x, local_130.y, local_130.z);
    MTXConcat(local_60, auStack_f0, local_60);
    MTXConcat(j3dSys.getViewMtx(), local_60, auStack_c0);

    GXLoadPosMtxImm(auStack_c0, 0);
    GXLoadNrmMtxImm(auStack_c0, 0);

    JGeometry::TVec3<f32> local_184;
    JGeometry::TVec3<f32> local_190;
    JGeometry::TVec3<f32> local_19c;
    JGeometry::TVec3<f32> local_1a8;
    local_184.set(12.5f, 12.5f, 0.0f);
    local_190.set(12.5f, -12.5f, 0.0f);
    local_19c.set(-12.5f, -12.5f, 0.0f);
    local_1a8.set(-12.5f, 12.5f, 0.0f);
    local_13c.x = 0.0f;
    local_13c.y = 0.0f;
    local_13c.z = 0.0f;
    local_148.x = 1.0f;
    local_148.y = 1.0f;
    local_148.z = 0.0f;
    local_154.x = 1.0f;
    local_154.y = -1.0f;
    local_154.z = 0.0f;
    local_160.x = -1.0f;
    local_160.y = -1.0f;
    local_160.z = 0.0f;
    local_16c.x = -1.0f;
    local_16c.y = 1.0f;
    local_16c.z = 0.0f;

    local_13c.normalize();
    local_148.normalize();
    local_154.normalize();
    local_160.normalize();
    local_16c.normalize();

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXNormal3f32(local_13c.x, local_13c.y, local_13c.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(0.5f, 0.5f);
    GXPosition3f32(local_184.x, local_184.y, local_184.z);
    GXNormal3f32(local_148.x, local_148.y, local_148.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(local_190.x, local_190.y, local_190.z);
    GXNormal3f32(local_154.x, local_154.y, local_154.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(local_19c.x, local_19c.y, local_19c.z);
    GXNormal3f32(local_160.x, local_160.y, local_160.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(local_1a8.x, local_1a8.y, local_1a8.z);
    GXNormal3f32(local_16c.x, local_16c.y, local_16c.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(local_184.x, local_184.y, local_184.z);
    GXNormal3f32(local_148.x, local_148.y, local_148.z);
    GXColor4u8(0xff, 0xff, 0xff, uVar6);
    GXTexCoord2f32(1.0f, 0.0f);
    GXEnd();

    i_particle->setInvisibleParticleFlag();
}

void dPa_hermiteEcallBack_c::setOldPosP(cXyz const* param_0, cXyz const* param_1) {
    field_0x10 = param_0;
    field_0x14 = param_1;
}

void dPa_hermiteEcallBack_c::executeAfter(JPABaseEmitter* i_emitter) {
    JGeometry::TVec3<f32> aTStack_68;
    JGeometry::TVec3<f32> local_74(field_0x10->x, field_0x10->y, field_0x10->z);
    JGeometry::TVec3<f32> local_80(field_0xc->x, field_0xc->y, field_0xc->z);
    JGeometry::TVec3<f32> local_8c;
    JGeometry::TVec3<f32> local_98;

    i_emitter->setGlobalTranslation(local_80);

    if (i_emitter->checkStatus(2) == 0) {
        local_98.x = 0.5f * (local_80.x - local_74.x);
        local_98.y = 0.5f * (local_80.y - local_74.y);
        local_98.z = 0.5f * (local_80.z - local_74.z);
        local_8c.x = 0.5f * (local_74.x - field_0x14->x);
        local_8c.y = 0.5f * (local_74.y - field_0x14->y);
        local_8c.z = 0.5f * (local_74.z - field_0x14->z);

        f32 fVar2 = field_0xc->abs(*field_0x10);
        f32 fVar1 = (0.1f * fVar2) * mRate;
        if (mMaxCnt != 0) {
            if (fVar1 > mMaxCnt) {
                fVar1 = mMaxCnt;
            }
        }
    
        if (fVar1 > 1.0f) {
            f32 dVar9 = 1.0f / fVar1;
            f32 dVar8 = dVar9;
            for (dVar8 = dVar9; dVar8 < 1.0f; dVar8 += dVar9) {
                aTStack_68.cubic(local_74, local_8c, local_98, local_80, dVar8);
                JPABaseParticle* particle = i_emitter->createParticle();
                if (particle != NULL) {
                    particle->setOffsetPosition(aTStack_68);
                }
            }
        }
    }
}

void dPa_hermiteEcallBack_c::setup(JPABaseEmitter* i_emitter, cXyz const* param_1,
                                   csXyz const* param_2, s8 param_3) {
    field_0xc = param_1;
    mRate = 1.0f;
    mMaxCnt = 0;
}

void dPa_particleTracePcallBack_c::execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle) {
    if (i_particle->getAge() > 0) {
        Vec* vec = (Vec*)i_emitter->getUserWork();
        JGeometry::TVec3<f32> local_24;
        i_particle->getOffsetPosition(&local_24);
        local_24.x += vec->x;
        local_24.y += vec->y;
        local_24.z += vec->z;
        i_particle->setOffsetPosition(local_24);
    }
}
