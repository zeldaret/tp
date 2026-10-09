#include "cr/interp/interp.hpp"

#include "xform.hpp"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_camera_mng.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_mtx.h"
#include <JSystem/J3DGraphAnimator/J3DModel.h>
#include <JSystem/J3DGraphAnimator/J3DModelData.h>
#include <JSystem/J3DGraphAnimator/J3DMtxBuffer.h>
#include <JSystem/J3DGraphBase/J3DMaterial.h>
#include <JSystem/J3DGraphBase/J3DSys.h>
#include <JSystem/J3DGraphBase/J3DTexture.h>
#include <JSystem/JParticle/JPAEmitter.h>
#include <JSystem/JParticle/JPAParticle.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <deque>
#include <unordered_map>
#include <vector>

namespace cr::interp {

namespace {

    constexpr uint32_t kInvalidTick = 0xFFFFFFFFu;
    constexpr float kModelJumpDistSq = 1000.0f * 1000.0f;
    constexpr float kCameraJumpDist = 1000.0f;
    constexpr float kCameraMinQuatDot = 0.92f;
    constexpr float kCameraJumpFovy = 15.0f;

    struct ModelEntry {
        std::vector<Xform> cur;
        std::vector<Xform> prev;
        float curScale[3] = {1.0f, 1.0f, 1.0f};
        float prevScale[3] = {1.0f, 1.0f, 1.0f};
        const void* modelData = nullptr;
        uint32_t curTick = kInvalidTick;
        uint32_t prevTick = kInvalidTick;
        uint32_t viewTick = kInvalidTick;
        uint32_t seenTick = 0;
        uint16_t jointNum = 0;
        uint16_t evlpNum = 0;
        bool poseOk = false;
        bool jump = false;
        uint32_t snapTick = kInvalidTick;
        const void* shapeA = nullptr;
        const void* shapeB = nullptr;
    };

    constexpr float kMtxJumpDist = 300.0f;
    constexpr float kTexMtxJumpDist = 0.5f;

    constexpr float kPaneJumpDist = 200.0f;
    constexpr float kPaneMatchDist = 80.0f;
    constexpr float kPaneScaleSnapRatio = 0.02f;
    constexpr float kExplicitDimsJumpDist = 400.0f;
    constexpr float kExplicitSizeJumpRatio = 0.5f;
    constexpr float kKeyedJumpDist = 1000.0f;
    constexpr float kRibbonJumpDist = 300.0f;

    template <size_t N>
    struct Tracked {
        float prev[N];
        float cur[N];
        uint32_t tick = 0;
        bool hasPrev = false;
    };

    using MtxEntry = Tracked<12>;
    using PaneEntry = Tracked<12>;

    struct Mat12 {
        float m[12];
        float dims[2];
        uint32_t key;
    };

    struct ExplicitEntry {
        float cur[12];
        float prev[12];
        float dims[2] = {0.0f, 0.0f};
        float prevDims[2] = {0.0f, 0.0f};
        bool hasDims = false;
        bool hasPrev = false;
        uint32_t key = 0;
    };

    struct ExplicitFrame {
        uint32_t tick = kInvalidTick;
        std::vector<ExplicitEntry> cur;
        std::vector<Mat12> prev;
        std::vector<bool> claimed;
    };

    struct PaneSnap {
        uint32_t lockTick = kInvalidTick;
        uint32_t jumpTick = kInvalidTick;
        float jumpTrans = 0.0f;
        float jumpScale = 0.0f;
    };
    using SrtEntry = Tracked<5>;

    template <size_t N>
    bool advance(Tracked<N>& rEntry, const float* pData, uint32_t tick) {
        if (rEntry.tick != tick) {
            if (rEntry.tick + 1 == tick) {
                std::memcpy(rEntry.prev, rEntry.cur, sizeof(rEntry.prev));
                rEntry.hasPrev = true;
            } else {
                rEntry.hasPrev = false;
            }
            std::memcpy(rEntry.cur, pData, sizeof(rEntry.cur));
            rEntry.tick = tick;
        }

        return rEntry.hasPrev && std::memcmp(rEntry.cur, pData, sizeof(rEntry.cur)) == 0;
    }

    template <class Map>
    void pruneStale(Map& rMap, uint32_t tick) {
        for (auto it = rMap.begin(); it != rMap.end();) {
            if (it->second.tick + 2 < tick) {
                it = rMap.erase(it);
            } else {
                ++it;
            }
        }
    }

    constexpr float kShadowMatchDist = 150.0f;
    constexpr float kShadowJumpDist = 300.0f;

    struct ShadowEntry {
        float world[12];
        float prevWorld[12];
        bool hasPrev = false;
    };

    struct ShadowFrame {
        std::vector<ShadowEntry> entries;
        std::vector<bool> claimed;
        std::unordered_map<const void*, size_t> index;
        uint32_t tick = kInvalidTick;
    };

    struct CameraPose {
        Xform world;
        float fovy = 0.0f;
    };

    struct CameraState {
        const camera_process_class* cam = nullptr;
        CameraPose cur;
        CameraPose prev;
        uint32_t curTick = kInvalidTick;
        bool curValid = false;
        bool prevValid = false;
        bool cut = false;
    };

    struct TexMtxBackup {
        J3DTexMtx* pTexMtx;
        float mtx[12];
    };

    struct InfoBackup {
        J3DTexMtxInfo* pInfo;
        J3DTextureSRTInfo srt;
        float effect[16];
    };

    struct CameraBackup {
        Mtx viewMtx;
        Mtx invViewMtx;
        Mtx viewMtxNoTrans;
        Mtx44 projMtx;
        Mtx44 projViewMtx;
        Mtx sysViewMtx;
        cXyz eye;
        f32 fovy;
    };

    struct State {
        std::atomic<bool> enabled{false};
        std::atomic<bool> wanted{false};
        bool inDraw = false;
        bool replay = false;
        bool item3D = false;
        uint32_t tick = 0;
        std::unordered_map<J3DModel*, ModelEntry> models;
        std::unordered_map<const void*, MtxEntry> mtxs;
        std::unordered_map<uint64_t, PaneEntry> panes;
        std::unordered_map<const void*, PaneSnap> paneSnaps;
        std::unordered_map<const void*, uint8_t> paneCalls;
        std::unordered_map<const void*, uint8_t> localCalls;
        std::unordered_map<const void*, ExplicitFrame> explicitFrames;
        float pendingDims[2] = {0.0f, 0.0f};
        bool pendingDimsValid = false;
        uint32_t pendingKey = 0;
        uint32_t scope = 0;
        float outDims[2] = {0.0f, 0.0f};
        bool outDimsValid = false;
        std::unordered_map<uint64_t, Tracked<4>> sequenced;
        uint8_t sequenceCalls[8] = {};
        bool drawing = false;
        bool matrixSuppressed = false;
        std::unordered_map<const void*, SrtEntry> srts;
        ShadowFrame shadowCur[2];
        ShadowFrame shadowPrev[2];
        std::deque<std::vector<unsigned char>> scratch;
        std::vector<J3DModel*> viewed;
        std::vector<J3DModel*> posed;
        std::vector<J3DModel*> texPosed;
        std::vector<TexMtxBackup> texBackups;
        std::vector<InfoBackup> infoBackups;
        CameraState camera;
        CameraBackup backup;
        bool cameraApplied = false;
        float drawAlpha = 1.0f;
        std::vector<std::pair<JPABaseParticle*, JGeometry::TVec3<f32>>> shifted;
    };

    State& state() {
        static State sState;
        return sState;
    }

    camera_process_class* findCamera() {
        if (dComIfGp_getWindowNum() == 0) {
            return nullptr;
        }

        return dComIfGp_getCamera(dComIfGp_getWindow(0)->getCameraID());
    }

    bool isMainView(camera_process_class* pCamera) {
        return pCamera != nullptr && std::memcmp(j3dSys.mViewMtx, pCamera->view.viewMtx, sizeof(Mtx)) == 0;
    }

    bool canInterpolatePose(J3DModel* pModel) {
        if (pModel->mMtxBuffer == nullptr || pModel->mMtxBuffer->mpAnmMtx == nullptr) {
            return false;
        }

        if (pModel->mSkinDeform != nullptr || pModel->mDeformData != nullptr) {
            return false;
        }

        return !pModel->checkFlag(J3DMdlFlag_SkinPosCpu | J3DMdlFlag_SkinNrmCpu);
    }

    void capturePose(State& rState, J3DModel* pModel, ModelEntry& rEntry) {
        const uint32_t tick = rState.tick;
        const uint16_t jointNum = pModel->mModelData->getJointNum();
        uint16_t evlpNum = pModel->mModelData->getWEvlpMtxNum();
        if (pModel->mMtxBuffer->mpWeightEvlpMtx == nullptr) {
            evlpNum = 0;
        }
        const size_t count = static_cast<size_t>(jointNum) + evlpNum + 1;

        const bool sameLayout = rEntry.modelData == pModel->mModelData && rEntry.jointNum == jointNum && rEntry.evlpNum == evlpNum;

        const bool advance = rEntry.curTick + 1 == tick && sameLayout && rEntry.cur.size() == count;
        const bool keepPrev = rEntry.curTick == tick && sameLayout;

        if (advance) {
            rEntry.prev.swap(rEntry.cur);
            std::memcpy(rEntry.prevScale, rEntry.curScale, sizeof(rEntry.prevScale));
            rEntry.prevTick = rEntry.curTick;
        } else if (!keepPrev) {
            rEntry.prev.clear();
            rEntry.prevTick = kInvalidTick;
        }

        rEntry.modelData = pModel->mModelData;
        rEntry.jointNum = jointNum;
        rEntry.evlpNum = evlpNum;
        rEntry.cur.resize(count);

        for (uint16_t i = 0; i < jointNum; i++) {
            decompose(&pModel->mMtxBuffer->mpAnmMtx[i][0][0], rEntry.cur[i]);
        }
        for (uint16_t i = 0; i < evlpNum; i++) {
            decompose(&pModel->mMtxBuffer->mpWeightEvlpMtx[i][0][0], rEntry.cur[jointNum + i]);
        }
        decompose(&pModel->mBaseTransformMtx[0][0], rEntry.cur[count - 1]);

        rEntry.curScale[0] = pModel->mBaseScale.x;
        rEntry.curScale[1] = pModel->mBaseScale.y;
        rEntry.curScale[2] = pModel->mBaseScale.z;
        rEntry.curTick = tick;

        rEntry.jump = rEntry.snapTick == tick;
        if (!rEntry.jump && rEntry.prevTick + 1 == tick && rEntry.prev.size() == count) {
            for (size_t i = 0; i < count; i++) {
                if (translationDistSq(rEntry.prev[i], rEntry.cur[i]) > kModelJumpDistSq) {
                    rEntry.jump = true;
                    break;
                }
            }
        }
    }

    void writePose(J3DModel* pModel, const ModelEntry& rEntry) {
        for (uint16_t i = 0; i < rEntry.jointNum; i++) {
            std::memcpy(pModel->mMtxBuffer->mpAnmMtx[i], rEntry.cur[i].m, sizeof(Mtx));
        }
        for (uint16_t i = 0; i < rEntry.evlpNum; i++) {
            std::memcpy(pModel->mMtxBuffer->mpWeightEvlpMtx[i], rEntry.cur[rEntry.jointNum + i].m, sizeof(Mtx));
        }
        std::memcpy(pModel->mBaseTransformMtx, rEntry.cur.back().m, sizeof(Mtx));
        pModel->mBaseScale.x = rEntry.curScale[0];
        pModel->mBaseScale.y = rEntry.curScale[1];
        pModel->mBaseScale.z = rEntry.curScale[2];
    }

    void applyInterpolatedPose(J3DModel* pModel, const ModelEntry& rEntry, float alpha) {
        float tmp[12];

        for (uint16_t i = 0; i < rEntry.jointNum; i++) {
            lerpXform(rEntry.prev[i], rEntry.cur[i], alpha, tmp);
            std::memcpy(pModel->mMtxBuffer->mpAnmMtx[i], tmp, sizeof(Mtx));
        }
        for (uint16_t i = 0; i < rEntry.evlpNum; i++) {
            const size_t index = static_cast<size_t>(rEntry.jointNum) + i;
            lerpXform(rEntry.prev[index], rEntry.cur[index], alpha, tmp);
            std::memcpy(pModel->mMtxBuffer->mpWeightEvlpMtx[i], tmp, sizeof(Mtx));
        }

        lerpXform(rEntry.prev.back(), rEntry.cur.back(), alpha, tmp);
        std::memcpy(pModel->mBaseTransformMtx, tmp, sizeof(Mtx));
        pModel->mBaseScale.x = rEntry.prevScale[0] + (rEntry.curScale[0] - rEntry.prevScale[0]) * alpha;
        pModel->mBaseScale.y = rEntry.prevScale[1] + (rEntry.curScale[1] - rEntry.prevScale[1]) * alpha;
        pModel->mBaseScale.z = rEntry.prevScale[2] + (rEntry.curScale[2] - rEntry.prevScale[2]) * alpha;
    }

    bool captureCamera(camera_process_class* pCamera, CameraPose& rOut) {
        decompose(&pCamera->view.invViewMtx[0][0], rOut.world);
        if (!rOut.world.rigid) {
            return false;
        }

        rOut.fovy = pCamera->view.fovy;
        return true;
    }

    bool isCameraCut(const CameraPose& rPrev, const CameraPose& rCur) {
        if (translationDistSq(rPrev.world, rCur.world) > kCameraJumpDist * kCameraJumpDist) {
            return true;
        }

        if (std::fabs(quatDot(rPrev.world.q, rCur.world.q)) < kCameraMinQuatDot) {
            return true;
        }

        return std::fabs(rCur.fovy - rPrev.fovy) > kCameraJumpFovy;
    }

    void applyCamera(State& rState, camera_process_class* pCamera, float alpha) {
        view_class& rView = pCamera->view;
        CameraBackup& rBackup = rState.backup;
        std::memcpy(rBackup.viewMtx, rView.viewMtx, sizeof(Mtx));
        std::memcpy(rBackup.invViewMtx, rView.invViewMtx, sizeof(Mtx));
        std::memcpy(rBackup.viewMtxNoTrans, rView.viewMtxNoTrans, sizeof(Mtx));
        std::memcpy(rBackup.projMtx, rView.projMtx, sizeof(Mtx44));
        std::memcpy(rBackup.projViewMtx, rView.projViewMtx, sizeof(Mtx44));
        std::memcpy(rBackup.sysViewMtx, j3dSys.mViewMtx, sizeof(Mtx));
        rBackup.eye = rView.lookat.eye;
        rBackup.fovy = rView.fovy;

        const CameraPose& rPrev = rState.camera.prev;
        const CameraPose& rCur = rState.camera.cur;

        Mtx world;
        lerpXform(rPrev.world, rCur.world, alpha, &world[0][0]);

        Mtx view;
        cMtx_inverse(world, view);

        std::memcpy(rView.invViewMtx, world, sizeof(Mtx));
        std::memcpy(rView.viewMtx, view, sizeof(Mtx));
        std::memcpy(rView.viewMtxNoTrans, view, sizeof(Mtx));
        rView.viewMtxNoTrans[0][3] = 0.0f;
        rView.viewMtxNoTrans[1][3] = 0.0f;
        rView.viewMtxNoTrans[2][3] = 0.0f;
        std::memcpy(j3dSys.mViewMtx, view, sizeof(Mtx));

        rView.lookat.eye.x = world[0][3];
        rView.lookat.eye.y = world[1][3];
        rView.lookat.eye.z = world[2][3];

        rView.fovy = rPrev.fovy + (rCur.fovy - rPrev.fovy) * alpha;
        if (rView.fovy != rBackup.fovy) {
            C_MTXPerspective(rView.projMtx, rView.fovy, rView.aspect, rView.near, rView.far);
#if WIDESCREEN_SUPPORT
            mDoGph_gInf_c::setWideZoomProjection(rView.projMtx);
#endif
        }
        cMtx_concatProjView(rView.projMtx, rView.viewMtx, rView.projViewMtx);

        rState.cameraApplied = true;
    }

    void restoreCamera(State& rState, camera_process_class* pCamera) {
        view_class& rView = pCamera->view;
        const CameraBackup& rBackup = rState.backup;
        std::memcpy(rView.viewMtx, rBackup.viewMtx, sizeof(Mtx));
        std::memcpy(rView.invViewMtx, rBackup.invViewMtx, sizeof(Mtx));
        std::memcpy(rView.viewMtxNoTrans, rBackup.viewMtxNoTrans, sizeof(Mtx));
        std::memcpy(rView.projMtx, rBackup.projMtx, sizeof(Mtx44));
        std::memcpy(rView.projViewMtx, rBackup.projViewMtx, sizeof(Mtx44));
        std::memcpy(j3dSys.mViewMtx, rBackup.sysViewMtx, sizeof(Mtx));
        rView.lookat.eye = rBackup.eye;
        rView.fovy = rBackup.fovy;
        rState.cameraApplied = false;
    }

    bool usesDiffDisplayList(J3DModel* pModel) {
        J3DModelData* pData = pModel->mModelData;
        return pData->getMaterialNum() != 0 && pData->getMaterialNodePointer(0)->getSharedDisplayListObj() != nullptr && !pData->isLocked();
    }

    void rebuildDiff(J3DModel* pModel) {
        j3dSys.setModel(pModel);
        pModel->mModelData->syncJ3DSysFlags();
        pModel->diff();
    }

    bool isScreenSpaceWaterEffect(const J3DTexMtxInfo& rInfo, const float projCur[4][4]) {
        const Mtx44& e = rInfo.mEffectMtx;
        if (e[2][2] != -1.0f || e[0][1] != 0.0f || e[0][3] != 0.0f || e[1][0] != 0.0f || e[1][3] != 0.0f || e[2][0] != 0.0f || e[2][1] != 0.0f ||
            e[2][3] != 0.0f || projCur[0][0] == 0.0f || projCur[1][1] == 0.0f) {
            return false;
        }

        auto plausible = [](float effect, float proj) {
            const float ratio = std::fabs(effect / proj);
            return std::fabs(ratio - 1.0f) < 1e-3f || std::fabs(ratio - 0.49f) < 1e-3f;
        };
        return plausible(e[0][0], projCur[0][0]) && plausible(e[1][1], projCur[1][1]);
    }

    void buildWaterEffect(const J3DTexMtxInfo& rInfo, const float projCur[4][4], const float projDraw[4][4], Mtx out) {
        const Mtx44& e = rInfo.mEffectMtx;
        std::memset(&out[0][0], 0, sizeof(Mtx));
        const float scaleS = e[0][0] / projCur[0][0];
        const float scaleT = e[1][1] / projCur[1][1];
        out[0][0] = e[0][0] * projDraw[0][0] / projCur[0][0];
        out[0][2] = e[0][2] + (projDraw[0][2] - projCur[0][2]) * scaleS;
        out[1][1] = e[1][1] * projDraw[1][1] / projCur[1][1];
        out[1][2] = e[1][2] + (projDraw[1][2] - projCur[1][2]) * scaleT;
        out[2][2] = -1.0f;
    }

    void backupTexMtx(State& rState, J3DTexMtx* pTexMtx) {
        TexMtxBackup backup;
        backup.pTexMtx = pTexMtx;
        std::memcpy(backup.mtx, &pTexMtx->getMtx()[0][0], sizeof(backup.mtx));
        rState.texBackups.push_back(backup);
    }

    void overrideWaterEffect(State& rState, J3DTexMtxInfo& rInfo, const float projCur[4][4], const float projDraw[4][4]) {
        InfoBackup backup;
        backup.pInfo = &rInfo;
        backup.srt = rInfo.mSRT;
        std::memcpy(backup.effect, rInfo.mEffectMtx, sizeof(backup.effect));
        rState.infoBackups.push_back(backup);

        const J3DTextureSRTInfo& rSrt = rInfo.mSRT;
        const float srtCur[5] = {rSrt.mScaleX, rSrt.mScaleY, static_cast<float>(rSrt.mRotation), rSrt.mTranslationX, rSrt.mTranslationY};
        float srtOut[5];
        const float* pSrt = resolveTexSrt(&rInfo, srtCur, srtOut);
        rInfo.mSRT.mScaleX = pSrt[0];
        rInfo.mSRT.mScaleY = pSrt[1];
        rInfo.mSRT.mRotation = static_cast<s16>(static_cast<s32>(pSrt[2]));
        rInfo.mSRT.mTranslationX = pSrt[3];
        rInfo.mSRT.mTranslationY = pSrt[4];

        Mtx effect;
        buildWaterEffect(rInfo, projCur, projDraw, effect);
        rInfo.setEffectMtx(effect);
    }

    bool applyWaterMaterial(State& rState, J3DModel* pModel, J3DMaterial* pMaterial, camera_process_class* pCamera) {
        constexpr u32 kMaxTexGen = 8;
        const u32 texGenNum = std::min<u32>(pMaterial->getTexGenNum(), kMaxTexGen);

        const float (*projDraw)[4] = pCamera->view.projMtx;
        const float (*projCur)[4] = rState.cameraApplied ? rState.backup.projMtx : pCamera->view.projMtx;

        bool water[kMaxTexGen] = {};
        bool anyWater = false;
        for (u32 j = 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx != nullptr && isScreenSpaceWaterEffect(pTexMtx->getTexMtxInfo(), projCur)) {
                water[j] = true;
                anyWater = true;
            }
        }

        if (!anyWater) {
            return false;
        }

        for (u32 j = 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx == nullptr) {
                continue;
            }

            backupTexMtx(rState, pTexMtx);
            if (water[j]) {
                overrideWaterEffect(rState, pTexMtx->getTexMtxInfo(), projCur, projDraw);
            }
        }

        MtxP anmMtx = pModel->getAnmMtx(pMaterial->getJoint()->getJntNo());
        if (j3dSys.checkFlag(0x40000000)) {
            pMaterial->getTexGenBlock()->calcPostTexMtx(anmMtx);
        } else {
            pMaterial->getTexGenBlock()->calc(anmMtx);
        }
        return true;
    }

    bool lerpMaterialTexMtx(State& rState, J3DMaterial* pMaterial) {
        bool changed = false;
        const u32 texGenNum = pMaterial->getTexGenNum();
        for (u32 j = 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx == nullptr) {
                continue;
            }

            float* pLive = &pTexMtx->getMtx()[0][0];
            float scratch[12];
            if (resolveTexMtx(pLive, scratch) == pLive) {
                continue;
            }

            backupTexMtx(rState, pTexMtx);
            std::memcpy(pLive, scratch, sizeof(scratch));
            changed = true;
        }
        return changed;
    }

    void applyInterpolatedTexMtx(State& rState, J3DModel* pModel, camera_process_class* pCamera) {
        if (!usesDiffDisplayList(pModel)) {
            return;
        }

        J3DModelData* pData = pModel->mModelData;
        j3dSys.setModel(pModel);
        pData->syncJ3DSysFlags();

        bool changed = false;
        for (u16 i = 0; i < pData->getMaterialNum(); i++) {
            J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
            if (pCamera != nullptr && applyWaterMaterial(rState, pModel, pMaterial, pCamera)) {
                changed = true;
            }
            if (lerpMaterialTexMtx(rState, pMaterial)) {
                changed = true;
            }
        }

        if (changed) {
            rebuildDiff(pModel);
            rState.texPosed.push_back(pModel);
        }
    }

    void restoreTexMtx(State& rState) {
        for (const TexMtxBackup& rBackup : rState.texBackups) {
            std::memcpy(&rBackup.pTexMtx->getMtx()[0][0], rBackup.mtx, sizeof(rBackup.mtx));
        }
        rState.texBackups.clear();

        for (const InfoBackup& rBackup : rState.infoBackups) {
            rBackup.pInfo->mSRT = rBackup.srt;
            std::memcpy(rBackup.pInfo->mEffectMtx, rBackup.effect, sizeof(rBackup.effect));
        }
        rState.infoBackups.clear();

        for (J3DModel* pModel : rState.texPosed) {
            rebuildDiff(pModel);
        }
        rState.texPosed.clear();
    }

    void applyPendingEnable(State& rState) {
        const bool wanted = rState.wanted.load();
        if (rState.enabled.load() == wanted) {
            return;
        }

        rState.models.clear();
        rState.mtxs.clear();
        rState.panes.clear();
        rState.paneSnaps.clear();
        rState.sequenced.clear();
        rState.explicitFrames.clear();
        rState.srts.clear();
        rState.viewed.clear();
        rState.posed.clear();
        rState.texPosed.clear();
        rState.texBackups.clear();
        rState.infoBackups.clear();
        rState.shadowCur[0] = rState.shadowCur[1] = ShadowFrame();
        rState.shadowPrev[0] = rState.shadowPrev[1] = ShadowFrame();
        rState.shifted.clear();
        rState.camera = CameraState();
        rState.enabled.store(wanted);
    }

}  // namespace

bool isEnabled() {
    return state().wanted.load(std::memory_order_relaxed);
}

void setEnabled(bool enabled) {
    state().wanted.store(enabled);
}

bool isReplayDraw() {
    return state().replay;
}

float drawAlpha() {
    State& rState = state();
    return rState.enabled.load(std::memory_order_relaxed) ? rState.drawAlpha : 1.0f;
}

void beginTick() {
    State& rState = state();
    applyPendingEnable(rState);
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.tick++;
    rState.viewed.clear();
}

void endTick() {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    const uint32_t tick = rState.tick;

    for (auto it = rState.models.begin(); it != rState.models.end();) {
        if (it->second.seenTick + 2 < tick) {
            it = rState.models.erase(it);
        } else {
            ++it;
        }
    }

    pruneStale(rState.mtxs, tick);
    pruneStale(rState.panes, tick);
    pruneStale(rState.sequenced, tick);
    pruneStale(rState.explicitFrames, tick);
    pruneStale(rState.srts, tick);

    CameraState& rCamera = rState.camera;
    camera_process_class* pCamera = findCamera();

    CameraPose next;
    if (pCamera == nullptr || !captureCamera(pCamera, next)) {
        rCamera.curValid = false;
        rCamera.prevValid = false;
        rCamera.cam = nullptr;
        return;
    }

    if (rCamera.curValid && rCamera.cam == pCamera && rCamera.curTick + 1 == tick) {
        rCamera.prev = rCamera.cur;
        rCamera.prevValid = true;
    } else {
        rCamera.prevValid = false;
    }

    rCamera.cur = next;
    rCamera.curValid = true;
    rCamera.curTick = tick;
    rCamera.cam = pCamera;
    rCamera.cut = rCamera.prevValid && isCameraCut(rCamera.prev, rCamera.cur);
}

void beginDraw(float alpha, bool ticked) {
    State& rState = state();
    rState.scratch.clear();
    applyPendingEnable(rState);
    rState.drawAlpha = alpha;
    rState.replay = !ticked;
    rState.drawing = rState.enabled.load(std::memory_order_relaxed);
    rState.paneCalls.clear();
    rState.localCalls.clear();
    rState.pendingKey = 0;
    std::memset(rState.sequenceCalls, 0, sizeof(rState.sequenceCalls));

    if (!rState.enabled.load(std::memory_order_relaxed) || alpha >= 1.0f) {
        return;
    }

    rState.inDraw = true;
    rState.posed.clear();

    const uint32_t tick = rState.tick;

    camera_process_class* pCamera = findCamera();
    const CameraState& rCamera = rState.camera;
    const bool cameraInterp =
        pCamera != nullptr && rCamera.cam == pCamera && rCamera.curValid && rCamera.prevValid && !rCamera.cut && rCamera.curTick == tick;

    if (cameraInterp) {
        applyCamera(rState, pCamera, alpha);
    }

    for (J3DModel* pModel : rState.viewed) {
        auto it = rState.models.find(pModel);
        if (it == rState.models.end()) {
            continue;
        }

        ModelEntry& rEntry = it->second;
        if (rEntry.viewTick != tick) {
            continue;
        }

        applyInterpolatedTexMtx(rState, pModel, pCamera);

        const bool pose = rEntry.poseOk && !rEntry.jump && rEntry.curTick == tick && rEntry.prevTick + 1 == tick;
        if (!pose && !cameraInterp) {
            continue;
        }

        if (pose) {
            applyInterpolatedPose(pModel, rEntry, alpha);
            rState.posed.push_back(pModel);
        }

        pModel->mMtxBuffer->swapDrawMtx();
        pModel->mMtxBuffer->swapNrmMtx();
        pModel->viewCalc();
    }
}

void endDraw() {
    State& rState = state();
    rState.replay = false;
    rState.drawing = false;
    if (!rState.inDraw) {
        return;
    }

    for (J3DModel* pModel : rState.posed) {
        auto it = rState.models.find(pModel);
        if (it != rState.models.end()) {
            writePose(pModel, it->second);
        }
    }
    rState.posed.clear();

    restoreTexMtx(rState);

    if (rState.cameraApplied) {
        camera_process_class* pCamera = findCamera();
        if (pCamera != nullptr) {
            restoreCamera(rState, pCamera);
        }
        rState.cameraApplied = false;
    }

    rState.inDraw = false;
}

void setItem3DList(bool active) {
    state().item3D = active;
}

void trackModelShapes(J3DModel* pModel, const void* pShapeA, const void* pShapeB) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    ModelEntry& rEntry = rState.models[pModel];
    if (rEntry.shapeA != pShapeA || rEntry.shapeB != pShapeB) {
        rEntry.shapeA = pShapeA;
        rEntry.shapeB = pShapeB;
        rEntry.snapTick = rState.tick;
    }
}

void onModelViewCalc(J3DModel* pModel) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || rState.inDraw) {
        return;
    }

    if (rState.item3D || pModel->mModelData == nullptr || !isMainView(findCamera())) {
        return;
    }

    const uint32_t tick = rState.tick;

    ModelEntry& rEntry = rState.models[pModel];
    rEntry.seenTick = tick;

    rEntry.poseOk = canInterpolatePose(pModel);
    if (rEntry.poseOk) {
        capturePose(rState, pModel, rEntry);
    } else {
        rEntry.curTick = kInvalidTick;
        rEntry.prevTick = kInvalidTick;
    }

    if (rEntry.viewTick != tick) {
        rEntry.viewTick = tick;
        rState.viewed.push_back(pModel);
    }
}

namespace {

    const float* resolveTracked(State& rState, const void* pKey, const float* pData, float jumpDist, float distScale, float* pScratch) {
        const uint32_t tick = rState.tick;

        MtxEntry& rEntry = rState.mtxs[pKey];
        const bool steady = advance(rEntry, pData, tick);
        if (!rState.inDraw || !steady) {
            return pData;
        }

        Xform prev, cur;
        decompose(rEntry.prev, prev);
        decompose(rEntry.cur, cur);

        const float origin = std::sqrt(cur.m[3] * cur.m[3] + cur.m[7] * cur.m[7] + cur.m[11] * cur.m[11]);
        if (std::sqrt(translationDistSq(prev, cur)) - distScale * origin > jumpDist) {
            return pData;
        }

        lerpXform(prev, cur, rState.drawAlpha, pScratch);
        return pScratch;
    }

}  // namespace

void loadPosMtxImm(const float mtx[3][4], unsigned int id) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || rState.matrixSuppressed || mtx == reinterpret_cast<const float(*)[4]>(j3dSys.mViewMtx)) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    float out[12];
    const float* pMtx = resolveTracked(rState, mtx, &mtx[0][0], kMtxJumpDist, 0.6f, out);
    GXLoadPosMtxImm(pMtx == out ? reinterpret_cast<const float(*)[4]>(out) : mtx, id);
}

void loadTexMtxImm(const float mtx[3][4], unsigned int id, int type) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || type != GX_MTX3x4) {
        GXLoadTexMtxImm(mtx, id, static_cast<GXTexMtxType>(type));
        return;
    }

    float out[12];
    const float* pMtx = resolveTracked(rState, mtx, &mtx[0][0], kTexMtxJumpDist, 0.0f, out);
    GXLoadTexMtxImm(pMtx == out ? reinterpret_cast<const float(*)[4]>(out) : mtx, id, GX_MTX3x4);
}

const float* resolveTexMtx(const float* pMtx, float* pScratch) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return pMtx;
    }

    const uint32_t tick = rState.tick;

    MtxEntry& rEntry = rState.mtxs[pMtx];
    const bool steady = advance(rEntry, pMtx, tick);
    if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
        return pMtx;
    }

    float delta[12];
    for (int i = 0; i < 12; i++) {
        delta[i] = rEntry.cur[i] - rEntry.prev[i];
    }

    for (int i = 0; i < 12; i++) {
        if (i == 3 || i == 7) {
            delta[i] -= std::round(delta[i]);
        } else if (std::fabs(delta[i]) > kTexMtxJumpDist * 8.0f) {
            return pMtx;
        }
    }

    for (int i = 0; i < 12; i++) {
        pScratch[i] = rEntry.prev[i] + delta[i] * rState.drawAlpha;
    }
    return pScratch;
}

const float* resolveTexSrt(const void* pKey, const float* pCur, float* pScratch) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return pCur;
    }

    const uint32_t tick = rState.tick;

    SrtEntry& rEntry = rState.srts[pKey];
    const bool steady = advance(rEntry, pCur, tick);
    if (!rState.inDraw || !steady) {
        return pCur;
    }

    float delta[5];
    for (int i = 0; i < 5; i++) {
        delta[i] = rEntry.cur[i] - rEntry.prev[i];
    }
    if (delta[2] > 32768.0f) {
        delta[2] -= 65536.0f;
    } else if (delta[2] < -32768.0f) {
        delta[2] += 65536.0f;
    }

    delta[3] -= std::round(delta[3]);
    delta[4] -= std::round(delta[4]);

    if (std::fabs(delta[0]) > kTexMtxJumpDist || std::fabs(delta[1]) > kTexMtxJumpDist) {
        return pCur;
    }

    for (int i = 0; i < 5; i++) {
        pScratch[i] = rEntry.prev[i] + delta[i] * rState.drawAlpha;
    }
    return pScratch;
}

void loadShadowMtx(const float mtx[3][4], unsigned int id) {
    State& rState = state();
    camera_process_class* pCamera = findCamera();
    if (!rState.enabled.load(std::memory_order_relaxed) || pCamera == nullptr) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    const int slot = id == GX_PNMTX0 ? 0 : 1;
    ShadowFrame& rCur = rState.shadowCur[slot];
    ShadowFrame& rPrev = rState.shadowPrev[slot];
    if (rCur.tick != rState.tick) {
        rPrev = std::move(rCur);
        rCur = ShadowFrame();
        rCur.tick = rState.tick;
        rPrev.claimed.assign(rPrev.entries.size(), false);
    }

    Mtx tickView;
    std::memcpy(tickView, rState.cameraApplied ? rState.backup.viewMtx : pCamera->view.viewMtx, sizeof(Mtx));
    Mtx invTickView;
    cMtx_inverse(tickView, invTickView);

    Mtx world;
    cMtx_concat(invTickView, mtx, world);

    const void* pKey = mtx;
    auto found = rCur.index.find(pKey);
    if (found == rCur.index.end()) {
        ShadowEntry entry;
        std::memcpy(entry.world, &world[0][0], sizeof(entry.world));

        size_t best = rPrev.entries.size();
        float bestDist = kShadowMatchDist * kShadowMatchDist;
        for (size_t i = 0; i < rPrev.entries.size(); i++) {
            if (rPrev.claimed[i]) {
                continue;
            }

            const float* pOld = rPrev.entries[i].world;
            const float dx = pOld[3] - world[0][3];
            const float dy = pOld[7] - world[1][3];
            const float dz = pOld[11] - world[2][3];
            const float dist = dx * dx + dy * dy + dz * dz;
            if (dist < bestDist) {
                bestDist = dist;
                best = i;
            }
        }

        if (best < rPrev.entries.size()) {
            rPrev.claimed[best] = true;
            std::memcpy(entry.prevWorld, rPrev.entries[best].world, sizeof(entry.prevWorld));
            entry.hasPrev = true;
        }

        rCur.index[pKey] = rCur.entries.size();
        rCur.entries.push_back(entry);
        found = rCur.index.find(pKey);
    }

    const ShadowEntry& rEntry = rCur.entries[found->second];
    if (!rState.inDraw || !rEntry.hasPrev || std::memcmp(rEntry.world, &world[0][0], sizeof(rEntry.world)) != 0) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    Xform prevWorld, curWorld;
    decompose(rEntry.prevWorld, prevWorld);
    decompose(rEntry.world, curWorld);
    if (std::sqrt(translationDistSq(prevWorld, curWorld)) > kShadowJumpDist) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    Mtx lerped;
    lerpXform(prevWorld, curWorld, rState.drawAlpha, &lerped[0][0]);

    Mtx out;
    cMtx_concat(j3dSys.mViewMtx, lerped, out);
    GXLoadPosMtxImm(out, id);
}

void* frameScratch(unsigned bytes) {
    State& rState = state();
    rState.scratch.emplace_back(bytes);
    return rState.scratch.back().data();
}

bool resolveRibbon(const float* pPrev, const float* pCur, const signed char* pPrevNrm, const signed char* pCurNrm, unsigned vertCount, float* pOutPos,
                   signed char* pOutNrm) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.inDraw || vertCount < 2 || (vertCount & 1) != 0) {
        return false;
    }

    const float alpha = rState.drawAlpha;
    const float jumpSq = kRibbonJumpDist * kRibbonJumpDist;

    for (unsigned k = 0; k < vertCount / 2; k++) {
        const float* a0 = pPrev + k * 6;
        const float* a1 = a0 + 3;
        const float* b0 = pCur + k * 6;
        const float* b1 = b0 + 3;
        const signed char* n0 = pPrevNrm + k * 6;
        const signed char* n1 = n0 + 3;
        const signed char* m0 = pCurNrm + k * 6;
        const signed char* m1 = m0 + 3;

        float keep = 0.0f;
        float swap = 0.0f;
        for (int c = 0; c < 3; c++) {
            const float k0 = b0[c] - a0[c];
            const float k1 = b1[c] - a1[c];
            const float s0 = b0[c] - a1[c];
            const float s1 = b1[c] - a0[c];
            keep += k0 * k0 + k1 * k1;
            swap += s0 * s0 + s1 * s1;
        }
        if (std::min(keep, swap) > jumpSq) {
            return false;
        }

        if (swap < keep) {
            std::swap(a0, a1);
            std::swap(n0, n1);
        }

        for (int c = 0; c < 3; c++) {
            pOutPos[k * 6 + c] = a0[c] + (b0[c] - a0[c]) * alpha;
            pOutPos[k * 6 + 3 + c] = a1[c] + (b1[c] - a1[c]) * alpha;
            pOutNrm[k * 6 + c] = static_cast<signed char>(std::lround(n0[c] + (m0[c] - n0[c]) * alpha));
            pOutNrm[k * 6 + 3 + c] = static_cast<signed char>(std::lround(n1[c] + (m1[c] - n1[c]) * alpha));
        }
    }
    return true;
}

namespace {

    const float* resolvePaneKeyed(State& rState, const void* pPane, uint64_t key, const float* pLocal, float* pScratch) {
        const uint32_t tick = rState.tick;

        PaneEntry& rEntry = rState.panes[key];
        const bool steady = advance(rEntry, pLocal, tick);
        if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
            return pLocal;
        }

        Xform prev, cur;
        decompose(rEntry.prev, prev);
        decompose(rEntry.cur, cur);
        const bool scoped = rState.scope != 0;
        if (std::sqrt(translationDistSq(prev, cur)) > (scoped ? kKeyedJumpDist : kPaneJumpDist)) {
            return pLocal;
        }

        auto found = scoped ? rState.paneSnaps.end() : rState.paneSnaps.find(pPane);
        if (found != rState.paneSnaps.end() && found->second.jumpTick == tick) {
            const PaneSnap& rJump = found->second;
            if (std::sqrt(translationDistSq(prev, cur)) > rJump.jumpTrans) {
                return pLocal;
            }
            for (int col = 0; col < 2; col++) {
                const float prevLen = std::sqrt(rEntry.prev[col] * rEntry.prev[col] + rEntry.prev[4 + col] * rEntry.prev[4 + col]);
                const float curLen = std::sqrt(rEntry.cur[col] * rEntry.cur[col] + rEntry.cur[4 + col] * rEntry.cur[4 + col]);
                if (std::fabs(curLen - prevLen) > rJump.jumpScale * std::max(prevLen, curLen)) {
                    return pLocal;
                }
            }
        }

        lerpXform(prev, cur, rState.drawAlpha, pScratch);

        if (found != rState.paneSnaps.end() && found->second.lockTick == tick) {
            pScratch[3] = rEntry.cur[3];
            pScratch[7] = rEntry.cur[7];
            pScratch[11] = rEntry.cur[11];
        }
        return pScratch;
    }

}  // namespace

const float* resolvePaneLocal(const void* pPane, const float* pLocal, float* pScratch) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return pLocal;
    }

    uint64_t index = 0;
    const uint64_t scopeMix = static_cast<uint64_t>(rState.scope) * 0x9E3779B97F4A7C15ull;
    if (rState.scope == 0 && rState.drawing) {
        uint8_t& rCalls = rState.localCalls[pPane];
        index = rCalls < 255 ? rCalls++ : 255;
    }

    return resolvePaneKeyed(rState, pPane, ((static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pPane)) << 8) | index) ^ scopeMix, pLocal, pScratch);
}

void beginExplicitDims(float width, float height) {
    State& rState = state();
    rState.pendingDims[0] = width;
    rState.pendingDims[1] = height;
    rState.pendingDimsValid = true;
}

void endExplicitDims(float* pWidth, float* pHeight) {
    State& rState = state();
    if (rState.outDimsValid) {
        *pWidth = rState.outDims[0];
        *pHeight = rState.outDims[1];
    }
    rState.outDimsValid = false;
}

const float* resolvePaneExplicit(const void* pPane, const float* pLocal, float* pScratch) {
    State& rState = state();
    const bool hasDims = rState.pendingDimsValid;
    const float dims[2] = {rState.pendingDims[0], rState.pendingDims[1]};
    const uint32_t key = rState.pendingKey != 0 ? rState.pendingKey : rState.scope;
    rState.pendingKey = 0;
    rState.pendingDimsValid = false;
    rState.outDimsValid = false;
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.drawing) {
        return pLocal;
    }

    const uint32_t tick = rState.tick;

    uint8_t& rCalls = rState.paneCalls[pPane];
    const size_t callIndex = rCalls < 255 ? rCalls++ : 255;

    ExplicitFrame& rFrame = rState.explicitFrames[pPane];
    if (rFrame.tick != tick) {
        rFrame.prev.clear();
        if (rFrame.tick + 1 == tick) {
            for (const ExplicitEntry& rOld : rFrame.cur) {
                Mat12 old;
                std::memcpy(old.m, rOld.cur, sizeof(old.m));
                std::memcpy(old.dims, rOld.dims, sizeof(old.dims));
                old.key = rOld.key;
                rFrame.prev.push_back(old);
            }
        }
        rFrame.cur.clear();
        rFrame.claimed.assign(rFrame.prev.size(), false);
        rFrame.tick = tick;
    }

    const bool known = callIndex < rFrame.cur.size();
    if (!known || std::memcmp(rFrame.cur[callIndex].cur, pLocal, sizeof(rFrame.cur[callIndex].cur)) != 0 ||
        (hasDims && std::memcmp(rFrame.cur[callIndex].dims, dims, sizeof(dims)) != 0)) {
        if (known) {
            return pLocal;
        }

        ExplicitEntry entry;
        entry.key = key;
        std::memcpy(entry.cur, pLocal, sizeof(entry.cur));
        entry.hasDims = hasDims;
        if (hasDims) {
            std::memcpy(entry.dims, dims, sizeof(entry.dims));
        }

        const float sizeAllow = hasDims ? kExplicitSizeJumpRatio * std::max(dims[0], dims[1]) : 0.0f;
        const float matchDist = std::max(rFrame.prev.size() > 1 ? kPaneMatchDist : kPaneJumpDist, sizeAllow);
        float bestDistSq = matchDist * matchDist;
        size_t best = rFrame.prev.size();
        if (key != 0) {
            for (size_t i = 0; i < rFrame.prev.size(); i++) {
                if (!rFrame.claimed[i] && rFrame.prev[i].key == key) {
                    best = i;
                    break;
                }
            }
        }

        for (size_t i = 0; key == 0 && i < rFrame.prev.size(); i++) {
            if (rFrame.claimed[i]) {
                continue;
            }

            const float* pOld = rFrame.prev[i].m;
            const float dx = pOld[3] - pLocal[3];
            const float dy = pOld[7] - pLocal[7];
            const float dz = pOld[11] - pLocal[11];
            const float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                best = i;
            }
        }

        if (best < rFrame.prev.size()) {
            rFrame.claimed[best] = true;
            std::memcpy(entry.prev, rFrame.prev[best].m, sizeof(entry.prev));
            std::memcpy(entry.prevDims, rFrame.prev[best].dims, sizeof(entry.prevDims));
            entry.hasPrev = true;
        }
        rFrame.cur.push_back(entry);
    }

    const ExplicitEntry& rEntry = rFrame.cur[std::min(callIndex, rFrame.cur.size() - 1)];
    const bool matrixSame = std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0;
    const bool dimsSame = !rEntry.hasDims || std::memcmp(rEntry.prevDims, rEntry.dims, sizeof(rEntry.dims)) == 0;
    if (!rState.inDraw || !rEntry.hasPrev || (matrixSame && dimsSame)) {
        return pLocal;
    }

    const float maxDim = std::max(std::max(rEntry.dims[0], rEntry.dims[1]), std::max(rEntry.prevDims[0], rEntry.prevDims[1]));
    const float dimsJump = std::max(kExplicitDimsJumpDist, kExplicitSizeJumpRatio * maxDim);
    const float posJump = std::max(rEntry.key != 0 ? kKeyedJumpDist : kPaneJumpDist, rEntry.hasDims ? kExplicitSizeJumpRatio * maxDim : 0.0f);
    if (rEntry.hasDims && !dimsSame && std::fabs(rEntry.dims[0] - rEntry.prevDims[0]) < dimsJump &&
        std::fabs(rEntry.dims[1] - rEntry.prevDims[1]) < dimsJump) {
        for (int i = 0; i < 2; i++) {
            rState.outDims[i] = rEntry.prevDims[i] + (rEntry.dims[i] - rEntry.prevDims[i]) * rState.drawAlpha;
        }
        rState.outDimsValid = true;
    }

    if (matrixSame) {
        return pLocal;
    }

    for (int col = 0; col < 2; col++) {
        const float prevLen = std::sqrt(rEntry.prev[col] * rEntry.prev[col] + rEntry.prev[4 + col] * rEntry.prev[4 + col]);
        const float curLen = std::sqrt(rEntry.cur[col] * rEntry.cur[col] + rEntry.cur[4 + col] * rEntry.cur[4 + col]);
        if (rEntry.key == 0 && std::fabs(curLen - prevLen) > kPaneScaleSnapRatio * std::max(prevLen, curLen)) {
            return pLocal;
        }
    }

    Xform prev, cur;
    decompose(rEntry.prev, prev);
    decompose(rEntry.cur, cur);
    if (std::sqrt(translationDistSq(prev, cur)) > posJump) {
        return pLocal;
    }

    lerpXform(prev, cur, rState.drawAlpha, pScratch);
    return pScratch;
}

bool resolveSequenced(unsigned channel, const float* pCur, float* pOut, float jumpDist, int scaleIndex) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.drawing || channel >= 8) {
        return false;
    }

    uint8_t& rCalls = rState.sequenceCalls[channel];
    const uint64_t index = rCalls < 255 ? rCalls++ : 255;
    Tracked<4>& rEntry = rState.sequenced[(static_cast<uint64_t>(channel + 1) << 56) | index];
    const bool steady = advance(rEntry, pCur, rState.tick);
    if (!rState.inDraw || !steady) {
        return false;
    }

    const float limit = scaleIndex >= 0 ? jumpDist * std::fabs(rEntry.cur[scaleIndex]) : jumpDist;
    float delta[4];
    for (int i = 0; i < 4; i++) {
        delta[i] = rEntry.cur[i] - rEntry.prev[i];
        if (std::fabs(delta[i]) > limit) {
            return false;
        }
    }

    for (int i = 0; i < 4; i++) {
        pOut[i] = rEntry.prev[i] + delta[i] * rState.drawAlpha;
    }
    return true;
}

void setMatrixInterpSuppressed(bool suppressed) {
    state().matrixSuppressed = suppressed;
}

void setDrawScope(unsigned scope) {
    state().scope = scope + 1;
}

void clearDrawScope() {
    state().scope = 0;
}

void setExplicitKey(unsigned key) {
    state().pendingKey = key + 1;
}

void markPaneJump(const void* pPane, float transThreshold, float scaleRatio) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    PaneSnap& rSnap = rState.paneSnaps[pPane];
    rSnap.jumpTick = rState.tick;
    rSnap.jumpTrans = transThreshold;
    rSnap.jumpScale = scaleRatio;
}

void lockPanePosition(const void* pPane) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.paneSnaps[pPane].lockTick = rState.tick;
}

void beginEmitterDraw(JPABaseEmitter* pEmitter) {
    State& rState = state();
    if (!rState.inDraw) {
        return;
    }

    const float back = 1.0f - rState.drawAlpha;
    const JGeometry::TVec3<f32>& rScale = pEmitter->mGlobalScl;

    JPAList<JPABaseParticle>* lists[2] = {&pEmitter->mAlivePtclBase, &pEmitter->mAlivePtclChld};
    for (JPAList<JPABaseParticle>* pList : lists) {
        for (JPANode<JPABaseParticle>* pNode = pList->getFirst(); pNode != nullptr; pNode = pNode->getNext()) {
            JPABaseParticle* pParticle = pNode->getObject();
            if (pParticle->mAge < 1) {
                continue;
            }

            rState.shifted.emplace_back(pParticle, pParticle->mPosition);
            pParticle->mPosition.x -= pParticle->mVelocity.x * rScale.x * back;
            pParticle->mPosition.y -= pParticle->mVelocity.y * rScale.y * back;
            pParticle->mPosition.z -= pParticle->mVelocity.z * rScale.z * back;
        }
    }
}

void endEmitterDraw() {
    State& rState = state();
    for (auto& rPair : rState.shifted) {
        rPair.first->mPosition = rPair.second;
    }
    rState.shifted.clear();
}

}  // namespace cr::interp

extern "C" void cr_GXLoadPosMtxImm(const f32 mtx[3][4], u32 id) {
    cr::interp::loadPosMtxImm(mtx, id);
}
