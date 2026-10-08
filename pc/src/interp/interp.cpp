#include "cr/interp/interp.hpp"

#include "xform.hpp"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_camera_mng.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_mtx.h"
#include <JSystem/J3DGraphAnimator/J3DModel.h>
#include <JSystem/J3DGraphAnimator/J3DModelData.h>
#include <JSystem/J3DGraphAnimator/J3DMtxBuffer.h>
#include <JSystem/J3DGraphBase/J3DSys.h>
#include <JSystem/JParticle/JPAEmitter.h>
#include <JSystem/JParticle/JPAParticle.h>

#include <atomic>
#include <cstring>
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
    };

    constexpr float kMtxJumpDist = 300.0f;
    constexpr float kTexMtxJumpDist = 0.5f;

    struct MtxEntry {
        float prev[12];
        float cur[12];
        uint32_t tick = 0;
        bool hasPrev = false;
    };

    struct PaneEntry {
        float prev[12];
        float cur[12];
        uint32_t tick = 0;
        bool hasPrev = false;
    };

    constexpr float kPaneJumpDist = 200.0f;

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
        std::unordered_map<const void*, PaneEntry> panes;
        std::vector<J3DModel*> viewed;
        std::vector<J3DModel*> posed;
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

        rEntry.jump = false;
        if (rEntry.prevTick + 1 == tick && rEntry.prev.size() == count) {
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

    void applyPendingEnable(State& rState) {
        const bool wanted = rState.wanted.load();
        if (rState.enabled.load() == wanted) {
            return;
        }

        rState.models.clear();
        rState.mtxs.clear();
        rState.panes.clear();
        rState.viewed.clear();
        rState.posed.clear();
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

    for (auto it = rState.mtxs.begin(); it != rState.mtxs.end();) {
        if (it->second.tick + 2 < tick) {
            it = rState.mtxs.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = rState.panes.begin(); it != rState.panes.end();) {
        if (it->second.tick + 2 < tick) {
            it = rState.panes.erase(it);
        } else {
            ++it;
        }
    }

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
    applyPendingEnable(rState);
    rState.drawAlpha = alpha;
    rState.replay = !ticked;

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

        if (!rState.inDraw || !rEntry.hasPrev || std::memcmp(rEntry.cur, pData, sizeof(rEntry.cur)) != 0) {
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
    if (!rState.enabled.load(std::memory_order_relaxed) || mtx == reinterpret_cast<const float(*)[4]>(j3dSys.mViewMtx)) {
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

const float* resolvePaneLocal(const void* pPane, const float* pLocal, float* pScratch) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return pLocal;
    }

    const uint32_t tick = rState.tick;

    PaneEntry& rEntry = rState.panes[pPane];
    if (rEntry.tick != tick) {
        if (rEntry.tick + 1 == tick) {
            std::memcpy(rEntry.prev, rEntry.cur, sizeof(rEntry.prev));
            rEntry.hasPrev = true;
        } else {
            rEntry.hasPrev = false;
        }
        std::memcpy(rEntry.cur, pLocal, sizeof(rEntry.cur));
        rEntry.tick = tick;
    }

    if (!rState.inDraw || !rEntry.hasPrev || std::memcmp(rEntry.cur, pLocal, sizeof(rEntry.cur)) != 0 ||
        std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
        return pLocal;
    }

    Xform prev, cur;
    decompose(rEntry.prev, prev);
    decompose(rEntry.cur, cur);
    if (std::sqrt(translationDistSq(prev, cur)) > kPaneJumpDist) {
        return pLocal;
    }

    lerpXform(prev, cur, rState.drawAlpha, pScratch);
    return pScratch;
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
