#include "interp_internal.hpp"

namespace cr::interp::detail {

namespace {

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

}  // namespace

void pruneModels(State& rState) {
    const uint32_t tick = rState.tick;
    for (auto it = rState.model.entries.begin(); it != rState.model.entries.end();) {
        if (it->second.seenTick + 2 < tick) {
            it = rState.model.entries.erase(it);
        } else {
            ++it;
        }
    }
}

void applyModelsForDraw(State& rState, bool cameraInterp, float alpha) {
    rState.model.posed.clear();

    const uint32_t tick = rState.tick;
    camera_process_class* pCamera = findCamera();

    for (J3DModel* pModel : rState.model.viewed) {
        auto it = rState.model.entries.find(pModel);
        if (it == rState.model.entries.end()) {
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
            rState.model.posed.push_back(pModel);
        }

        pModel->mMtxBuffer->swapDrawMtx();
        pModel->mMtxBuffer->swapNrmMtx();
        pModel->viewCalc();
    }
}

void restoreModels(State& rState) {
    for (J3DModel* pModel : rState.model.posed) {
        auto it = rState.model.entries.find(pModel);
        if (it != rState.model.entries.end()) {
            writePose(pModel, it->second);
        }
    }
    rState.model.posed.clear();
}

}  // namespace cr::interp::detail

namespace cr::interp {

using namespace detail;

void setItem3DList(bool active) {
    state().model.item3D = active;
}

void snapModel(J3DModel* pModel) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.model.entries[pModel].snapTick = rState.tick;

    J3DModelData* pData = pModel->mModelData;
    for (u16 i = 0; i < pData->getMaterialNum(); i++) {
        J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
        for (u32 j = 0; j < pMaterial->getTexGenNum(); j++) {
            if (J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j)) {
                rState.tex.srts.erase(&pTexMtx->getTexMtxInfo());
                rState.matrix.tracked.erase(&pTexMtx->getMtx()[0][0]);
            }
        }
        for (u32 j = 0; j < 4; j++) {
            rState.tex.colors.erase(pMaterial->getTevColor(j));
            rState.tex.colors.erase(pMaterial->getTevKColor(j));
        }
        for (u32 j = 0; j < 2; j++) {
            rState.tex.colors.erase(pMaterial->getMatColor(j));
        }
    }
    for (u16 i = 0; i < pData->getShapeNum(); i++) {
        J3DTexMtxObj* pObj = pModel->getShapePacket(i)->getTexMtxObj();
        for (u16 j = 0; pObj != nullptr && j < pObj->getNumTexMtx(); j++) {
            rState.matrix.tracked.erase(&pObj->getMtx(j));
        }
    }
}

void trackModelShapes(J3DModel* pModel, const void* pShapeA, const void* pShapeB) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    ModelEntry& rEntry = rState.model.entries[pModel];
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

    if (pModel->mModelData == nullptr || (!rState.model.item3D && !isMainView(findCamera()))) {
        return;
    }

    const uint32_t tick = rState.tick;

    ModelEntry& rEntry = rState.model.entries[pModel];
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
        rState.model.viewed.push_back(pModel);
    }
}

}  // namespace cr::interp
