#ifndef D_PARTICLE_D_PARTICLE_H
#define D_PARTICLE_D_PARTICLE_H

#include "JSystem/JKernel/JKRSolidHeap.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "JSystem/JParticle/JPAEmitterManager.h"
#include "JSystem/JParticle/JPAParticle.h"
#include "SSystem/SComponent/c_m3d_g_pla.h"
#include "d/d_kankyo_tev_str.h"
#include "d/d_particle_name.h"


void dPa_cleanupGX();

class J3DAnmTexPattern;
class J3DModel;
class J3DModelData;
class JKRExpHeap;
class JKRSolidHeap;
class dKy_tevstr_c;
class fopAc_ac_c;

class dPa_levelEcallBack : public JPAEmitterCallBack {
public:
    virtual ~dPa_levelEcallBack() { cleanup(); }
    virtual void setup(JPABaseEmitter* i_emitter, const cXyz*, const csXyz*, s8) = 0;
    virtual void cleanup() {}
};

class mDoDvdThd_toMainRam_c;
class cBgS_PolyInfo;
class JPAEmitterManager;
class JPADrawInfo;
class J3DAnmBase;
class dPa_simpleData_c;

class dPa_simpleEcallBack : public JPAEmitterCallBack {
public:
    dPa_simpleEcallBack();
    JPABaseEmitter* create(JPAEmitterManager* i_mng, u16 i_id, u8);
    JPABaseEmitter* createEmitter(JPAEmitterManager* i_mng);
    u32 set(cXyz const* i_pos, dKy_tevstr_c const* i_tevstr, u8 i_prmAlpha,
            GXColor const& i_prmColor, GXColor const& i_envColor, int i_envAlpha, f32 param_7);

    virtual ~dPa_simpleEcallBack() {}
    virtual void executeAfter(JPABaseEmitter* i_emitter);
    virtual void draw(JPABaseEmitter* i_emitter);

    void removeEmitter() { mEmitter = NULL; }
    u16 getID() { return mID; }

    /* 0x04 */ JPABaseEmitter* mEmitter;
    /* 0x08 */ u16 mID;
    /* 0x0A */ u8 mGroupID;
    /* 0x0C */ s16 mDataNum;
    /* 0x0C */ u16 mMaxDataNum;
    /* 0x10 */ dPa_simpleData_c* mData;
};  // Size: 0x14

class dPa_windPcallBack : public JPAParticleCallBack {
public:
    virtual ~dPa_windPcallBack() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_modelPcallBack : public JPAParticleCallBack {
public:
    virtual void draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_modelEcallBack : public dPa_levelEcallBack {
public:
    struct model_c {
        bool set(J3DModelData*, dKy_tevstr_c const&, u8, void*, u8, u8);
        void setup();
        void cleanup();
        void draw(Mtx);

        model_c() { mModelData = NULL; }

        void reset() { mModelData = NULL; }

        u8 getRotAxis() { return mRotAxis; }
        J3DModelData* getModelData() { return mModelData; }

        J3DModelData* mModelData;
        J3DAnmBase* mAnm;
        dKy_tevstr_c mTevstr;
        u8 mRotAxis;
        u8 mAnmFrame;
        u8 field_0x392;
        u8 field_0x393;
    };

    dPa_modelEcallBack() { mModel = NULL; }

    static void create(u8);
    static void remove();
    static int setModel(JPABaseEmitter*, J3DModelData*, dKy_tevstr_c const&, u8, void*, u8, u8);
    static void resetModel(JPABaseEmitter*);
    static void setupModel(JPABaseEmitter*);
    static void drawModel(JPABaseEmitter*, f32 (*)[4]);
    static void cleanupModel(JPABaseEmitter*);
    static model_c* getModel(JPABaseEmitter*);
    static u8 getRotAxis(JPABaseEmitter*);

    virtual void draw(JPABaseEmitter*);
    virtual void drawAfter(JPABaseEmitter* param_0) { cleanupModel(param_0); }
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8);

    static void setModel(JPABaseEmitter* param_0, J3DModelData* param_1,
                         const dKy_tevstr_c& param_2, u8 param_3, J3DAnmTexPattern* param_4,
                         u8 param_5) {
        setModel(param_0, param_1, param_2, param_3, param_4, 0, param_5);
    }

    static dPa_modelEcallBack& getEcallback() { return mEcallback; }
    static dPa_modelEcallBack mEcallback;

    static dPa_modelPcallBack mPcallback;
    static model_c* mModel;
#if DEBUG
    static u8 mNum;
#endif
};

class dPa_selectTexEcallBack : public dPa_levelEcallBack {
public:
    dPa_selectTexEcallBack(u8 i_texNo) { mTexNo = (u8)i_texNo; }

    virtual ~dPa_selectTexEcallBack() {}
    virtual void draw(JPABaseEmitter*);
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8) {}

    /* 0x4 */ u8 mTexNo;
};

class dPa_setColorEcallBack : public dPa_levelEcallBack {
public:
    dPa_setColorEcallBack(const GXColor& color) { mColor = color; }

    virtual ~dPa_setColorEcallBack() {}
    virtual void draw(JPABaseEmitter* i_emitter) {
        UNUSED(i_emitter);
        GXSetTevColor(GX_TEVREG1, mColor);
    }
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8) {}

    /* 0x4 */ GXColor mColor;
};

class dPa_followEcallBack : public dPa_levelEcallBack {
public:
    dPa_followEcallBack(u8 param_0 = 0, u8 param_1 = 0);

    virtual ~dPa_followEcallBack() {}
    virtual void execute(JPABaseEmitter*);
    virtual void draw(JPABaseEmitter*);
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8);
    virtual void cleanup() { end(); }
    virtual void end();

    void remove() { end(); }
    JPABaseEmitter* getEmitter() { return mpEmitter; }
    int isEnd() { return field_0x10 & 1; }

    /* 0x04 */ JPABaseEmitter* mpEmitter;
    /* 0x08 */ const cXyz* mpPosition;
    /* 0x0C */ const csXyz* mpRotation;
    /* 0x10 */ u8 field_0x10;
    /* 0x11 */ u8 field_0x11;
    /* 0x12 */ u8 field_0x12;
    /* 0x13 */ u8 field_0x13;
};

class dPa_fsenthPcallBack : public JPAParticleCallBack {
public:
    virtual ~dPa_fsenthPcallBack() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
    virtual void draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_light8EcallBack : public dPa_levelEcallBack {
public:
    virtual void draw(JPABaseEmitter*);
    virtual void drawAfter(JPABaseEmitter* i_emitter) {
        UNUSED(i_emitter);
        dPa_cleanupGX();
    }
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8);
};

class dPa_gen_b_light8EcallBack : public dPa_levelEcallBack {
public:
    virtual void draw(JPABaseEmitter*);
    virtual void drawAfter(JPABaseEmitter* i_emitter) {
        UNUSED(i_emitter);
        dPa_cleanupGX();
    }
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8);
};

class dPa_gen_d_light8EcallBack : public dPa_levelEcallBack {
public:
    virtual void draw(JPABaseEmitter*);
    virtual void drawAfter(JPABaseEmitter* i_emitter) {
        UNUSED(i_emitter);
        dPa_cleanupGX();
    }
    virtual void setup(JPABaseEmitter*, cXyz const*, csXyz const*, s8);
};

class dPa_light8PcallBack : public JPAParticleCallBack {
public:
    virtual ~dPa_light8PcallBack() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
    virtual void draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_gen_b_light8PcallBack : public JPAParticleCallBack {
public:
    virtual ~dPa_gen_b_light8PcallBack() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
    virtual void draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_gen_d_light8PcallBack : public JPAParticleCallBack {
public:
    virtual ~dPa_gen_d_light8PcallBack() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
    virtual void draw(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_wbPcallBack_c : public JPAParticleCallBack {
public:
    virtual ~dPa_wbPcallBack_c() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_particleTracePcallBack_c : public JPAParticleCallBack {
public:
    virtual ~dPa_particleTracePcallBack_c() {}
    virtual void execute(JPABaseEmitter* i_emitter, JPABaseParticle* i_particle);
};

class dPa_hermiteEcallBack_c : public dPa_levelEcallBack {
public:
    dPa_hermiteEcallBack_c() {}

    void setOldPosP(cXyz const*, cXyz const*);

    virtual ~dPa_hermiteEcallBack_c() {}
    virtual void executeAfter(JPABaseEmitter* i_emitter);
    virtual void setup(JPABaseEmitter* i_emitter, cXyz const*, csXyz const*, s8);

    void setRate(f32 rate) { mRate = rate; }
    void setMaxCnt(int i_maxCnt) { mMaxCnt = i_maxCnt; }

private:
    /* 0x04 */ f32 mRate;
    /* 0x08 */ int mMaxCnt;
    /* 0x0C */ cXyz const* field_0xc;
    /* 0x10 */ cXyz const* field_0x10;
    /* 0x14 */ cXyz const* field_0x14;
};

class dPa_simpleData_c {
public:
    ~dPa_simpleData_c();
    dPa_simpleData_c();

    cXyz mPosition;
    GXColor mPrmColor;
    GXColor mEnvColor;
};

class dPa_control_c {
public:
    class level_c {
    public:
        class emitter_c {
        public:
            void onActive();
            void entry(u32 i_id, u16 i_name, JPABaseEmitter* i_emitter,
                       dPa_levelEcallBack* i_callback);
            void cleanup();
            emitter_c() { mId = 0; }

            JPABaseEmitter* getEmitter() { return mEmitter; }
            emitter_c* getPre() { return mPre; }
            emitter_c* getNext() { return mNext; }
            void setPre(emitter_c* pre) { mPre = pre; }
            void setNext(emitter_c* next) { mNext = next; }

            u32 getId() { return mId; }
            void clearStatus() { mStatus = 0; }

#if DEBUG
            void onEventMove() { mStatus |= (u8)2; }
            void offEventMove() { mStatus &= (u8)~2; }
#else
            void onEventMove() { mStatus |= 2; }
            void offEventMove() { mStatus &= ~2; }
#endif
            BOOL isEventMove() { return mStatus & 2; }

            void offActive() { mStatus &= (u8)~1; }
            BOOL isActive() { return mStatus & 1; }
            u16 getNameId() { return mNameId; }
            dPa_levelEcallBack* getCallback() { return mCallback; }

        private:
            /* 0x00 */ u32 mId;
            /* 0x04 */ u16 mNameId;
            /* 0x06 */ u8 mStatus;
            /* 0x08 */ JPABaseEmitter* mEmitter;
            /* 0x0C */ dPa_levelEcallBack* mCallback;
            /* 0x10 */ emitter_c* mPre;
            /* 0x14 */ emitter_c* mNext;
        };  // Size: 0x18

        level_c();
        void execute();
        void execute(dPa_control_c::level_c::emitter_c* i_emitter);
        void cleanup();
        emitter_c* get(u32 i_id);
        void forceOnEventMove(u32 i_id);
        void allForceOnEventMove();
        JPABaseEmitter* getEmitter(u32 i_id);
        u32 entry(u16 i_name, JPABaseEmitter* i_emitter, dPa_levelEcallBack* i_callback);
        void addTable(dPa_control_c::level_c::emitter_c* i_emitter);
        void cutTable(dPa_control_c::level_c::emitter_c* i_emitter);

        static const int EMITTER_MAX = 0x80;

        /* 0x000 */ u32 mID;
        /* 0x004 */ u8 mFreeNo;
        /* 0x008 */ emitter_c mEmitter[EMITTER_MAX];
        /* 0xC08 */ emitter_c* mTable[0x100];
    };  // Size: 0x1008

    dPa_control_c();
    static u8 getRM_ID(u16 i_id);
    void createCommon(void const* i_res);
    void createRoomScene();
    bool readScene(u8 i_sceneNo, mDoDvdThd_toMainRam_c** i_ppCommand);
    void createScene(void const* i_res);
    bool removeRoomScene(bool);
    void removeScene(bool);
    void cleanup();
    void calc3D();
    void calc2D();
    void calcMenu();
    void draw(JPADrawInfo*, u8);
    void setHitMark(u16 i_type, fopAc_ac_c* i_actor, cXyz const* i_pos, csXyz const* i_angle,
                    cXyz const* i_scale, u32 param_6);
    void setWaterRipple(u32* o_emitterId, cBgS_PolyInfo& i_polyinfo, cXyz const* param_2,
                        f32 param_3, dKy_tevstr_c const* i_tevstr, cXyz const* param_5, s8 param_6);
    JPABaseEmitter* set(u8 param_0, u16 i_resID, cXyz const* i_pos, dKy_tevstr_c const* i_tevstr,
                        csXyz const* i_rotation, cXyz const* i_scale, u8 i_alpha,
                        dPa_levelEcallBack* i_callback, s8 param_8, GXColor const* i_prmColor,
                        GXColor const* i_envColor, cXyz const* i_particleScale, f32 i_ratio);
    u32 set(u32, u8, u16, cXyz const*, dKy_tevstr_c const*, csXyz const*, cXyz const*, u8,
            dPa_levelEcallBack*, s8, GXColor const*, GXColor const*, cXyz const*, f32);
    static s32 getPolyColor(cBgS_PolyInfo&, int, GXColor*, GXColor*, u8*, f32*);
    u32 setPoly(u32, u16, cBgS_PolyInfo&, cXyz const*, dKy_tevstr_c const*, csXyz const*,
                cXyz const*, int, dPa_levelEcallBack*, s8, cXyz const*);
    JPABaseEmitter* setPoly(u16, cBgS_PolyInfo&, cXyz const*, dKy_tevstr_c const*, csXyz const*,
                            cXyz const*, int, dPa_levelEcallBack*, s8, cXyz const*);
    bool newSimple(u16, u8, u32*);
    u32 setSimple(u16, cXyz const*, dKy_tevstr_c const*, u8, GXColor const&, GXColor const&, int,
                  f32);
    dPa_simpleEcallBack* getSimple(u16);
    u32 setStopContinue(u32);
    u32 setSimpleFoot(u32, u32*, cBgS_PolyInfo&, cXyz const*, dKy_tevstr_c const*, int,
                      csXyz const*, cXyz const*, dPa_levelEcallBack*, s8, cXyz const*);
    u16 setCommonPoly(u32*, cBgS_PolyInfo*, cXyz const*, cXyz const*, dKy_tevstr_c const*, u32, u32,
                      csXyz const*, cXyz const*, s8);

    void forceOnEventMove(u32 param_0) { mLevel.forceOnEventMove(param_0); }
    JPABaseEmitter* getEmitter(u32 param_0) { return mLevel.getEmitter(param_0); }

    u32 setNormal(u32 i_emitterID, u16 i_resID, const cXyz* i_pos, const dKy_tevstr_c* i_tevstr,
                  const csXyz* i_rotation, const cXyz* i_scale, u8 i_alpha,
                  dPa_levelEcallBack* i_callback, s8 param_8, const GXColor* i_prmColor,
                  const GXColor* i_envColor, const cXyz* i_particleScale, f32 i_ratio) {
        return set(i_emitterID, 0, i_resID, i_pos, i_tevstr, i_rotation, i_scale, i_alpha,
                   i_callback, param_8, i_prmColor, i_envColor, i_particleScale, i_ratio);
    }

    JPABaseEmitter* setNormal(u16 i_resID, const cXyz* i_pos, const dKy_tevstr_c* i_tevstr,
                              const csXyz* i_rotation, const cXyz* i_scale, u8 i_alpha,
                              dPa_levelEcallBack* i_callback, s8 param_8, const GXColor* i_prmColor,
                              const GXColor* i_envColor, const cXyz* i_particleScale, f32 i_ratio) {
        return set(0, i_resID, i_pos, i_tevstr, i_rotation, i_scale, i_alpha, i_callback, param_8,
                   i_prmColor, i_envColor, i_particleScale, i_ratio);
    }

    enum group_e {
        dPa_GROUP_NORMAL_e,
        dPa_GROUP_NORMAL_FOG_e,
        dPa_GROUP_NORMAL_P1_e,
        dPa_GROUP_PROJECTION_e,
        dPa_GROUP_NORMAL_PRI0_A_e,
        dPa_GROUP_NORMAL_PRI0_B_e,
        dPa_GROUP_FOG_PRI0_A_e,
        dPa_GROUP_FOG_PRI0_B_e,
        dPa_GROUP_FOG_PRI1_e,
        dPa_GROUP_FOG_PRI2_e,
        dPa_GROUP_FOG_PRI3_e,
        dPa_GROUP_FOG_PRI4_e,
        dPa_GROUP_DARKWORLD_e,
        dPa_GROUP_FOG_SCREEN_e,
        dPa_GROUP_2D_GAME_e,
        dPa_GROUP_2D_FORE_e,
        dPa_GROUP_2D_BACK_e,
        dPa_GROUP_2D_MENU_FORE_e,
        dPa_GROUP_2D_MENU_BACK_e,
    };

    void drawNormal(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_NORMAL_e); }
    void drawNormalFog(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_NORMAL_FOG_e); }
    void drawNormalP1(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_NORMAL_P1_e); }
    void drawProjection(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_PROJECTION_e); }
    void drawNormalPri0_A(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_NORMAL_PRI0_A_e); }
    void drawNormalPri0_B(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_NORMAL_PRI0_B_e); }
    void drawFogPri0_A(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI0_A_e); }
    void drawFogPri0_B(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI0_B_e); }
    void drawFogPri1(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI1_e); }
    void drawFogPri2(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI2_e); }
    void drawFogPri3(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI3_e); }
    void drawFogPri4(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_PRI4_e); }
    void drawDarkworld(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_DARKWORLD_e); }
    void drawFogScreen(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_FOG_SCREEN_e); }
    void draw2Dgame(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_2D_GAME_e); }
    void draw2Dfore(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_2D_FORE_e); }
    void draw2Dback(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_2D_BACK_e); }
    void draw2DmenuFore(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_2D_MENU_FORE_e); }
    void draw2DmenuBack(JPADrawInfo* i_drawInfo) { draw(i_drawInfo, dPa_GROUP_2D_MENU_BACK_e); }

    JKRSolidHeap* getHeap() { return mHeap; }
    JKRExpHeap* getResHeap() { return m_resHeap; }
    JKRSolidHeap* getSceneHeap() { return mSceneHeap; }
    void* getSceneRes() { return m_sceneRes; }

    u32 getHeapSize() { return mHeap->getTotalFreeSize(); }
    u32 getSceneHeapSize() { return mSceneHeap->getTotalFreeSize(); }

    void levelAllForceOnEventMove() { mLevel.allForceOnEventMove(); }

    // TODO: MWCC isn't inlining this on Wii.
    void levelExecute(u32 i_emitterID) {
        level_c::emitter_c* emitter = mLevel.get(i_emitterID);
        if (emitter != NULL) {
            mLevel.execute(emitter);
        }
    }

    static void onStatus(u8 status) { mStatus |= status; }
    static void offStatus(u8 status) {
        // TODO: reconcile this
#if DEBUG
        mStatus &= (u8)~status;
#else
        mStatus &= ~status;
#endif
    }
    static BOOL isStatus(u8 status) { return mStatus & status; }

    static dPa_selectTexEcallBack* getTsuboSelectTexEcallBack(int idx) { return &mTsubo[idx]; }

    static JPAEmitterManager* getEmitterManager() { return mEmitterMng; }
    int getEmitterNum() { return mEmitterMng->getEmitterNumber(); };
    int getParticleNum() { return mEmitterMng->getParticleNumber(); }

    static dPa_light8PcallBack* getLight8PcallBack() { return &mLight8PcallBack; }

    static dPa_gen_b_light8PcallBack* getGen_b_Light8PcallBack() { return &m_b_Light8PcallBack; }

    static dPa_gen_d_light8PcallBack* getGen_d_Light8PcallBack() { return &m_d_Light8PcallBack; }

    static dPa_gen_b_light8EcallBack* getGen_b_Light8EcallBack() { return &m_b_Light8EcallBack; }

    static dPa_gen_d_light8EcallBack* getGen_d_Light8EcallBack() { return &m_d_Light8EcallBack; }

    static dPa_light8EcallBack* getLight8EcallBack() { return &mLight8EcallBack; }

    static dPa_particleTracePcallBack_c* getParticleTracePCB() { return &mParticleTracePCB; }

    static dPa_fsenthPcallBack* getFsenthPcallBack() { return &mFsenthPcallBack; }

    static JPAParticleCallBack* getWaterBubblePcallBack() { return &mWaterBubblePcallBack; }

    static dPa_selectTexEcallBack mTsubo[8];
    static dPa_setColorEcallBack mLifeBall[3];
    static Mtx mWindViewMatrix;
    static JPAEmitterManager* mEmitterMng;
    static dPa_wbPcallBack_c mWaterBubblePcallBack;
    static dPa_fsenthPcallBack mFsenthPcallBack;
    static dPa_light8EcallBack mLight8EcallBack;
    static dPa_light8PcallBack mLight8PcallBack;
    static dPa_gen_b_light8EcallBack m_b_Light8EcallBack;
    static dPa_gen_b_light8PcallBack m_b_Light8PcallBack;
    static dPa_gen_d_light8EcallBack m_d_Light8EcallBack;
    static dPa_gen_d_light8PcallBack m_d_Light8PcallBack;
    static dPa_particleTracePcallBack_c mParticleTracePCB;
    static u8 mStatus;

private:
    /* 0x000 */ JKRSolidHeap* mHeap;
    /* 0x004 */ JPAResourceManager* mCommonResMng;
    /* 0x008 */ JKRExpHeap* m_resHeap;
    /* 0x00C */ JKRSolidHeap* mSceneHeap;
    /* 0x010 */ void* m_sceneRes;
    /* 0x014 */ JPAResourceManager* mSceneResMng;
    /* 0x018 */ u8 mSceneNo;
    /* 0x019 */ u8 mSimpleNum;
    /* 0x01A */ u8 field_0x1a;
#if DEBUG
    /* 0x01C */ dPa_simpleEcallBack mSimple[48];
#else
    /* 0x01C */ dPa_simpleEcallBack mSimple[25];
#endif
    /* 0x210 */ level_c mLevel;
#if DEBUG
    u8 mSceneCount;
#endif
};

#endif /* D_PARTICLE_D_PARTICLE_H */
