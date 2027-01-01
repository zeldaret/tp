/**
 * d_a_alink_link.inc
 * General Player Human action handling
 */

#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_canoe.h"
#include "d/actor/d_a_kytag05.h"
#include "d/actor/d_a_tag_mstop.h"
#include "d/actor/d_a_tag_mhint.h"

bool daAlink_c::checkNoSubjectModeCamera() {
    return dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Rotary") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Rampart2") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Allay") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayR") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayR2") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("AllayS") ||
           checkCargoCarry() ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("StreetP") ||
           dCam_getBody()->Type() == dCam_getBody()->GetCameraTypeFromCameraName("Street");
}

bool daAlink_c::acceptSubjectModeChange() {
    return dCam_getBody()->ChangeModeOK(4) &&
           !checkNoSubjectModeCamera() &&
           !checkAttentionLock() &&
           !checkHorseLieAnime() &&
           !checkEventRun() &&
           !checkModeFlg(0x310040) &&
           (checkNoUpperAnime() || checkHorseTiredAnime() || checkGrabAnime() || checkWolfGrabAnime()) &&
           !(checkWolf() && checkWolfWaitSlipPolygon() && mLinkAcch.ChkGroundHit());
}

int daAlink_c::checkSubjectAction() {
    if (acceptSubjectModeChange()) {
        onResetFlg0(RFLG0_UNK_4000000);

        if (dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x1000)) {
            if (checkModeFlg(0x400)) {
                if (checkCanoeRide()) {
                    return procCanoeSubjectivityInit();
                } else if (checkBoardRide()) {
                    return procBoardSubjectivityInit();
                } else {
                    return procHorseSubjectivityInit();
                }
            }

            if (checkModeFlg(0x20000)) {
                return procWolfRopeSubjectivityInit();
            }

            if (checkModeFlg(0x40000)) {
                return procCoSwimSubjectivityInit();
            }

            return procCoSubjectivityInit();
        }
    }

    return 0;
}

s16 daAlink_c::checkBodyAngleX(s16 i_angle) {
    if (checkWolf() || mProcID == PROC_PEEP_SUBJECTIVITY || mProcID == PROC_HOOKSHOT_WALL_SHOOT) {
        return i_angle;
    }

    Vec sp2C = { 0.0f, 0.0f, 0.0f };
    f32 var_f31 = 0.5f * mHeight;
    sp2C.y = var_f31;

    cXyz backbone1_pos;
    mDoMtx_multVecZero(mpLinkModel->getAnmMtx(1), &backbone1_pos);
    cXyz check_pos;

    if (i_angle >= 0) {
        sp2C.z = 25.0f;
    } else {
        sp2C.z = -25.0f;
    }

    mDoMtx_stack_c::transS(backbone1_pos);
    concatMagneBootMtx();
    mDoMtx_stack_c::ZXYrotM(i_angle, shape_angle.y, 0);
    mDoMtx_stack_c::multVec(&sp2C, &check_pos);

    if (commonLineCheck(&backbone1_pos, &check_pos)) {
        cXyz dist = check_pos - mLinkLinChk.GetCross();
        multVecMagneBootInvMtx(&dist);

        current.pos.x -= dist.x;
        current.pos.z -= dist.z;
    }

    return i_angle;
}

BOOL daAlink_c::setBodyAngleToCamera() {
    if (dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x10)) {
        field_0x310e = mCameraAngleX;
        field_0x3110 = mCameraAngleY;
        onEndResetFlg2(ERFLG2_UNK_20);

        s16 sp8;
#if PLATFORM_PC
        const bool tp_aim = checkThirdPersonAim();
        if (tp_aim) {
            if (!mThirdPersonAimPrev) {
                mThirdPersonLookYaw = shape_angle.y;
                mThirdPersonLookPitch = mBodyAngle.x;
            }
            shape_angle.y = mThirdPersonLookYaw;
            mBodyAngle.x = mThirdPersonLookPitch;
        }
        mThirdPersonAimPrev = tp_aim;
        const bool hd_cam = Config::enhancements.stickCameraEnabled() || Config::enhancements.third_person_aim.value;
        const bool hd_center = hd_cam && !tp_aim && mDoCPd_c::getHoldL(PAD_1);
        if (hd_center) {
            sp8 = (s16)((f32)mBodyAngle.x * std::pow(1.0f / 1.4f, DELTA_TIME));
        } else
#endif
        if (checkInputOnR()) {
            f32 var_f31 = 512.0f * mMoveValue * mMoveValue;
#if PLATFORM_PC
            if (tp_aim) {
                var_f31 = 600.0f * std::pow(mMoveValue, 1.2f) * 1.0f;
            }
#endif
            var_f31 *= DELTA_TIME;
            if (checkWolfEyeUp()) {
                var_f31 *= 0.6f;
            }

            if (dComIfGp_checkPlayerStatus0(0, 0x200000)) {
                var_f31 /= dComIfGp_getCameraZoomScale(field_0x317c);
            }

#if PLATFORM_PC
            f32 aim_yaw = var_f31 * cM_ssin(mStickAngle);
            f32 aim_pitch = var_f31 * cM_scos(mStickAngle);
            if (Config::input.invert_x_aiming) {
                aim_yaw = -aim_yaw;
            }
            if (Config::input.invert_y_aiming) {
                aim_pitch = -aim_pitch;
            }
            shape_angle.y = shape_angle.y + aim_yaw;
            if (tp_aim) {
                sp8 = mBodyAngle.x - aim_pitch;
            } else {
                sp8 = mBodyAngle.x + aim_pitch;
            }
#else
            shape_angle.y = shape_angle.y + (var_f31 * cM_ssin(mStickAngle));
            sp8 = mBodyAngle.x + (var_f31 * cM_scos(mStickAngle));
#endif

            if (checkNotItemSinkLimit() && sp8 > 0 && sp8 > mBodyAngle.x) {
                sp8 = mBodyAngle.x;
            }
        } else {
            sp8 = mBodyAngle.x;
        }

#if PLATFORM_PC
        if (hd_cam && !hd_center && !dComIfGp_checkCameraAttentionStatus(0, 8)) {
            f32 look_x = mDoCPd_c::getSubStickX3D(PAD_1);
            f32 look_y = mDoCPd_c::getSubStickY(PAD_1);
            f32 look_mag = JMAFastSqrt(look_x * look_x + look_y * look_y);
            if (look_mag > 0.08f) {
                f32 curve = std::pow((look_mag - 0.08f) / 0.92f, tp_aim ? 1.2f : 1.5f) / look_mag;
                f32 zoom = 1.0f;
                if (dComIfGp_checkPlayerStatus0(0, 0x200000)) {
                    zoom = 1.0f / dComIfGp_getCameraZoomScale(field_0x317c);
                }
                if (checkWolfEyeUp()) {
                    zoom *= 0.6f;
                }
                if (tp_aim) {
                    zoom *= 1.0f;
                }
                f32 yaw_step = std::clamp(look_x * curve * 600.0f * zoom, -12000.0f, 12000.0f) * DELTA_TIME;
                f32 pitch_step = std::clamp(look_y * curve * 400.0f * zoom, -8000.0f, 8000.0f) * DELTA_TIME;
                shape_angle.y = shape_angle.y - (s16)yaw_step;
                sp8 = tp_aim ? sp8 + (s16)pitch_step : sp8 - (s16)pitch_step;
            }
        }
#endif

#if PLATFORM_PC
        {
            float gyro_x = 0.0f, gyro_y = 0.0f;
            if (cr::input::gyro::getAimRate(&gyro_x, &gyro_y)) {
                f32 gyro_scale = 10430.0f / 30.0f * (Config::input.gyro_sensitivity / 10.0f) * DELTA_TIME;
                if (dComIfGp_checkPlayerStatus0(0, 0x200000)) {
                    gyro_scale /= dComIfGp_getCameraZoomScale(field_0x317c);
                }
                if (rainfall::render::isMirrored()) {
                    gyro_x = -gyro_x;
                }
                shape_angle.y = shape_angle.y - (s16)(gyro_x * gyro_scale * 1.3f);
                sp8 = sp8 + (s16)(gyro_y * gyro_scale);
            }
        }
#endif

        if (checkNotItemSinkLimit() && sp8 > 0) {
            cLib_addCalcAngleS(&sp8, 0, 5, 0x1000, 0x400);
        }

        s16 var_r29;
        if (!dComIfGp_checkPlayerStatus0(0, 0x202000) && mEquipItem == dItemNo_IRONBALL_e) {
            var_r29 = -10000;
        } else {
            var_r29 = mpHIO->mItem.m.mItemFPUpMaxUnk;
        }

        mBodyAngle.x = cLib_minMaxLimit<s16>((s16)sp8, var_r29, mpHIO->mItem.m.mItemFPMaxUnk);
        checkBodyAngleX(mBodyAngle.x);
        mCameraAngleX = mBodyAngle.x;
        mCameraAngleY = shape_angle.y;
#if PLATFORM_PC
        if (tp_aim) {
            mThirdPersonLookYaw = shape_angle.y;
            mThirdPersonLookPitch = mBodyAngle.x;
            setThirdPersonAimAngles();
        }
#endif
        return 1;
    }

#if PLATFORM_PC
    mThirdPersonAimPrev = false;
#endif
    return 0;
}

#if PLATFORM_PC
bool daAlink_c::checkHookshotHang() {
    return mProcID >= PROC_HOOKSHOT_ROOF_WAIT && mProcID <= PROC_HOOKSHOT_WALL_SHOOT;
}

bool daAlink_c::checkThirdPersonAim() {
    if (checkHookshotHang()) {
        return Config::enhancements.third_person_aim.value && !checkWolf() &&
               (mProcID == PROC_HOOKSHOT_ROOF_SHOOT || mProcID == PROC_HOOKSHOT_WALL_SHOOT);
    }
    return Config::enhancements.third_person_aim.value && !checkWolf() &&
           dComIfGp_checkPlayerStatus0(0, 0x5040) && !dComIfGp_checkPlayerStatus0(0, 0x202000);
}

bool daAlink_c::checkThirdPersonBowAim() {
    return checkThirdPersonAim() && checkBowAndSlingItem(mEquipItem) && mSight.getDrawFlg();
}

f32 daAlink_c::getThirdPersonAimRange() {
    f32 range = 2500.0f;
    if (checkBowAndSlingItem(mEquipItem)) {
        f32 flyDistance;
        f32 flySpeed;
        getArrowFlyData(&flyDistance, &flySpeed, FALSE);
        range = std::max(range, flyDistance);
    }
    return range;
}

cXyz daAlink_c::getThirdPersonAimStart() {
    if (mEquipItem == dItemNo_PACHINKO_e) {
        return mHeldItemRootPos;
    }
    if (checkBowItem(mEquipItem)) {
        return getBowArrowPos(mBodyAngle.x, shape_angle.y);
    }
    return eyePos;
}

dBgS_LinChk* daAlink_c::getThirdPersonAimLineCheck() {
    if (mEquipItem == dItemNo_BOOMERANG_e) {
        return &mBoomerangLinChk;
    }
    if (checkBowAndSlingItem(mEquipItem)) {
        return &mArrowLinChk;
    }
    if (checkHookshotItem(mEquipItem)) {
        return &mRopeLinChk;
    }
    return &mLinkLinChk;
}

f32 daAlink_c::getThirdPersonLinkDepth(const cXyz& i_eye, const cXyz& i_dir) {
    return std::max(0.0f, i_dir.inprod(eyePos - i_eye));
}

void daAlink_c::findThirdPersonAimTarget() {
    mThirdPersonAimDepth = 0.0f;
    if (!checkThirdPersonBowAim()) {
        return;
    }

    dCamera_c* camera = dCam_getBody();
    cXyz eye = camera->Eye();
    cXyz dir = camera->Center() - eye;
    if (dir.abs() < 1.0f) {
        return;
    }
    dir.normalize();

    const u32 arrowTargetGroup = 0x1A;
    const f32 linkDepth = getThirdPersonLinkDepth(eye, dir);
    const u32 attackType = mEquipItem == dItemNo_PACHINKO_e ? AT_TYPE_SLINGSHOT : AT_TYPE_ARROW;
    const fopAc_ac_c* horse = dComIfGp_getHorseActor();
    cCcD_CpsAttr aimLine;
    aimLine.Set(eye + dir * linkDepth, eye + dir * getThirdPersonAimRange(), 5.0f);

    dCcS* collision = dComIfG_Ccsp();
    for (u16 i = 0; i < collision->mObjTgCount; i++) {
        cCcD_Obj* target = collision->mpObjTg[i];
        if (target == NULL || !target->ChkTgSet() || !(target->GetTgType() & attackType) ||
            !(target->GetTgGrp() & arrowTargetGroup))
        {
            continue;
        }

        fopAc_ac_c* actor = target->GetAc();
        if (actor == NULL || actor == this || actor == horse || fopAcM_GetName(actor) == fpcNm_ARROW_e) {
            continue;
        }

        cCcD_ShapeAttr* shape = target->GetShapeAttr();
        cXyz hitPos;
        if (shape == NULL || !aimLine.CrossAtTg(*shape, &hitPos)) {
            continue;
        }

        const f32 depth = dir.inprod(hitPos - eye);
        if (depth > linkDepth && (mThirdPersonAimDepth == 0.0f || depth < mThirdPersonAimDepth)) {
            mThirdPersonAimDepth = depth;
        }
    }
}

void daAlink_c::setThirdPersonAimAngles() {
    dCamera_c* camera = dCam_getBody();
    cXyz eye = camera->Eye();
    cXyz dir = camera->Center() - eye;
    if (dir.abs() < 1.0f) {
        return;
    }
    dir.normalize();

    cXyz far_pos = eye + dir * getThirdPersonAimRange();
    cXyz line_start = eye + dir * getThirdPersonLinkDepth(eye, dir);
    cXyz target = far_pos;
    dBgS_LinChk* line_check = getThirdPersonAimLineCheck();
    line_check->Set(&line_start, &far_pos, this);
    if (dComIfG_Bgsp().LineCross(line_check)) {
        target = line_check->GetCross();
    }

    if (mThirdPersonAimDepth > 0.0f && mThirdPersonAimDepth < (target - eye).abs()) {
        target = eye + dir * mThirdPersonAimDepth;
    }

    cXyz to_target = target - getThirdPersonAimStart();
    multVecMagneBootInvMtx(&to_target);
    f32 horizontal = JMAFastSqrt(to_target.x * to_target.x + to_target.z * to_target.z);
    if (horizontal > 1.0f || fabsf(to_target.y) > 1.0f) {
        shape_angle.y = cM_atan2s(to_target.x, to_target.z);
        mBodyAngle.x = cM_atan2s(-to_target.y, horizontal);
    }

    if (mEquipItem == dItemNo_BOW_e || mEquipItem == dItemNo_BOMB_ARROW_e ||
        mEquipItem == dItemNo_HAWK_ARROW_e || mEquipItem == dItemNo_PACHINKO_e)
    {
        mSight.setPos(&target);
        mSight.onDrawFlg();
    }
}
#endif

void daAlink_c::setSubjectMode() {
    dComIfGp_setPlayerStatus0(0, 0x2000);
    seStartSystem(Z2SE_SUBJ_VIEW_IN);
}

BOOL daAlink_c::subjectCancelTrigger() {
    if (checkWolf() || checkNotBattleStage() || !checkSwordGet() ||
        (checkModeFlg(0x40000) && !checkEquipHeavyBoots()))
    {
        return itemTriggerCheck(BTN_B);
    }

    return false;
}

BOOL daAlink_c::checkSubjectEnd(BOOL i_isPlaySe) {
    setDoStatus(BUTTON_STATUS_BACK);

    if (checkEventRun() || checkEquipAnime() || doTrigger() || checkSetItemTrigger(dItemNo_HAWK_EYE_e) || subjectCancelTrigger() || checkEndResetFlg0(ERFLG0_FORCE_SUBJECT_CANCEL) || dComIfGp_checkCameraAttentionStatus(field_0x317c, 0x2000)) {
        if (i_isPlaySe) {
            seStartSystem(Z2SE_SUBJ_VIEW_OUT);
        }

        onResetFlg0(RFLG0_UNK_10000000);
        return true;
    }

    return false;
}

void daAlink_c::searchPeepObj(fopAc_ac_c* i_actor, void* i_data) {
    if (fopAcM_GetName(i_actor) == fpcNm_KYTAG05_e) {
        f32 var_f31 = current.pos.abs2(i_actor->current.pos);
        if (var_f31 < field_0x3478) {
            field_0x3478 = var_f31;
            fopAc_ac_c** var_r29 = (fopAc_ac_c**)i_data;
            *var_r29 = i_actor;
        }
    }
}

static int daAlink_searchPeepObj(fopAc_ac_c* i_actor, void* i_data) {
    daAlink_getAlinkActorClass()->searchPeepObj(i_actor, i_data);
    return 0;
}

int daAlink_c::procCoSubjectivityInit() {
    commonProcInit(PROC_SUBJECTIVITY);
    mNormalSpeed = 0.0f;

    setSubjectMode();
    mPrevAngleY = shape_angle.y;

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_WAIT, 0.0f, 3.0f);
    } else {
        setSingleAnimeBaseSpeed(ANM_WAIT, 0.0f, 3.0f);
    }

    return 1;
}

int daAlink_c::procCoSubjectivity() {
    onResetFlg0(RFLG0_UNK_4000000);
    setTalkStatus();

    if (orderTalk(1)) {
        return 1;
    }

    if ((checkWolf() && checkWolfGroundSpecialMode()) || (!checkWolf() && checkGroundSpecialMode())) {
        return 1;
    }

    if (checkSubjectEnd(FALSE) || (dComIfGp_checkPlayerStatus0(0, 0x200000) && checkSetItemTrigger(dItemNo_HAWK_EYE_e))) {
        seStartSystem(Z2SE_SUBJ_VIEW_OUT);
        checkWaitAction();
    } else if (!checkWolf() && (checkItemAction() || checkItemChangeFromButton())) {
        if (checkUpperReadyThrowAnime()) {
            mCameraAngleX = mBodyAngle.x;
        }

        return 1;
    } else {
        setBodyAngleToCamera();
#if PLATFORM_PC
        if (Config::enhancements.stickCameraEnabled() && !checkWolf()) {
            if (mDoCPd_c::getHoldL(PAD_1)) {
                s16 aim_yaw = shape_angle.y;
                mMaxSpeed = mpHIO->mNoActAtnMove.m.mMaxSpeed;
                field_0x2fe4 = aim_yaw;
                setSpeedAndAngleAtn();
                shape_angle.y = aim_yaw;
                setFootEffectProcType(3);
                setBlendAtnMoveAnime(-1.0f);
            } else {
                setNormalSpeedF(0.0f, mpHIO->mAtnMove.m.mDeceleration);
                setFootEffectProcType(3);
                setBlendMoveAnime(-1.0f);
            }
        }
#endif
    }

    return 1;
}

int daAlink_c::procCoSwimSubjectivityInit() {
    commonProcInit(PROC_SWIM_SUBJECTIVITY);
    mNormalSpeed = 0.0f;

    setSubjectMode();

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_SWIM_WAIT, mpHIO->mWolf.mWlSwim.m.mIdleAnmSpeedWeak,
                                    mpHIO->mWolf.mWlSwim.m.mIdleInterp);
    } else {
        setSingleAnimeBaseSpeed(ANM_SWIM_WAIT, mpHIO->mSwim.m.mWaitAnmSpeed,
                                mpHIO->mSwim.m.mWaitInterpolation);
    }

    dComIfGp_setPlayerStatus0(0, 0x100000);
    mProcVar2.field_0x300c = 0;

    return 1;
}

int daAlink_c::procCoSwimSubjectivity() {
    onResetFlg0(RFLG0_UNK_4000000);
    setTalkStatus();

    if (orderTalk(1)) {
        return 1;
    }

    if (checkNoResetFlg0(FLG0_SWIM_UP)) {
        setSwimUpDownOffset();
    }

    if (checkSubjectEnd(FALSE)) {
        seStartSystem(Z2SE_SUBJ_VIEW_OUT);

        if (checkWolf()) {
            procWolfSwimWaitInit(0);
        } else {
            procSwimWaitInit(0);
        }
    } else {
        setBodyAngleToCamera();
    }

    return 1;
}

int daAlink_c::procCoPeepSubjectivityInit() {
    commonProcInit(PROC_PEEP_SUBJECTIVITY);
    mNormalSpeed = 0.0f;

    if (checkWolf()) {
        setSingleAnimeWolfBaseSpeed(WANM_WAIT, 0.0f, 3.0f);
    } else {
        setSingleAnimeBaseSpeed(ANM_WAIT, 0.0f, 3.0f);
    }

    onPlayerNoDraw();
    setSpecialGravity(0.0f, maxFallSpeed, 0);
    speed.y = 0.0f;
    dComIfGp_setPlayerStatus0(0, 0x2000);
    field_0x3478 = 10000000.0f;
    mProcVar2.field_0x300c = shape_angle.y;

    return 1;
}

int daAlink_c::procCoPeepSubjectivity() {
    if (doTrigger() || peepSubjectCancelTrigger()) {
        kytag05_class* peep = NULL;
        fopAcIt_Executor((fopAcIt_ExecutorFunc)daAlink_searchPeepObj, &peep);

        if (peep != NULL) {
            mPeepExitID = peep->getSceneListID();
        }

        if (dComIfGp_event_compulsory(this, NULL, 0xFFFF)) {
            startPeepChange();
        }
    }

    return 1;
}

u32 daAlink_c::checkBoardRide() const {
    return mRideStatus == RIDETYPE_BOARD;
}

u32 daAlink_c::checkCanoeRide() const {
    return mRideStatus == RIDETYPE_CANOE;
}

u32 daAlink_c::checkHorseRide() const {
    return mRideStatus == RIDETYPE_HORSE;
}

MtxP daAlink_c::getLeftItemMatrix() {
    return mpLinkModel->getAnmMtx(mLeftItemJntNo);
}

u32 daAlink_c::checkBoarRide() const {
    return mRideStatus == RIDETYPE_BOAR;
}

u32 daAlink_c::checkSpinnerRide() const {
    return mRideStatus == RIDETYPE_SPINNER;
}

MtxP daAlink_c::getLeftHandMatrix() {
    return mpLinkModel->getAnmMtx(mLeftHandJntNo);
}

MtxP daAlink_c::getRightHandMatrix() {
    return mpLinkModel->getAnmMtx(mRightHandJntNo);
}

void daAlink_c::onSceneChangeArea(u8 i_exitID, u8 i_exitDirection, fopAc_ac_c* i_scexAc) {
    mExitID = i_exitID;
    mExitDirection = i_exitDirection;
    mpScnChg = (daScex_c*)i_scexAc;
}

MtxP daAlink_c::getRightItemMatrix() {
    return mpLinkModel->getAnmMtx(mRightItemJntNo);
}

u32 daAlink_c::checkPlayerNoDraw() {
    return dComIfGp_checkCameraAttentionStatus(field_0x317c, 2) ||
           checkNoResetFlg0(FLG0_PLAYER_NO_DRAW);
}

daAlink_c::daAlink_c()
    : mAnmHeap3(0),
      mAnmHeap4(0),
      mFaceBtpHeap(0x800),
      mFaceBtkHeap(0x400),
      mFaceBckHeap(0xC00),
      mAnmHeap9(0x800)
      {}
