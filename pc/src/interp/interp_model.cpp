#include "interp_internal.hpp"

namespace cr::interp::detail {

namespace {

    constexpr size_t kMaxTrackedArrayBytes = 0x40000;

    bool canInterpolatePose(J3DModel* pModel) {
        if (pModel->mMtxBuffer == nullptr || pModel->mMtxBuffer->mpAnmMtx == nullptr) {
            return false;
        }

        if (pModel->mSkinDeform != nullptr) {
            return false;
        }

        return !pModel->checkFlag(J3DMdlFlag_SkinPosCpu | J3DMdlFlag_SkinNrmCpu);
    }

    bool turnedTooFar(const Xform& rPrev, const Xform& rCur) {
        return rPrev.rigid && rCur.rigid && std::fabs(quatDot(rPrev.q, rCur.q)) < kModelMinQuatDot;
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
            size_t turnedJoints = 0;
            for (size_t i = 0; i < count; i++) {
                if (translationDistSq(rEntry.prev[i], rEntry.cur[i]) > kModelJumpDistSq) {
                    rEntry.jump = true;
                    break;
                }
                if (i < jointNum && turnedTooFar(rEntry.prev[i], rEntry.cur[i])) {
                    turnedJoints++;
                }
            }
            if (turnedJoints * 2 > jointNum || turnedTooFar(rEntry.prev.back(), rEntry.cur.back())) {
                rEntry.jump = true;
            }
        }
    }

    float deformAnmFrame(J3DModel* pModel) {
        J3DDeformData* pData = pModel->mDeformData;
        for (u16 i = 0; i < pData->getClusterNum(); i++) {
            J3DDeformer* pDeformer = pData->getClusterPointer(i)->getDeformer();
            if (pDeformer != nullptr && pDeformer->mAnmCluster != nullptr) {
                const float frame = pDeformer->mAnmCluster->getFrame();
                const float frameMax = pDeformer->mAnmCluster->getFrameMax();
                return frameMax > 0.0f && frame >= frameMax ? std::fmod(frame, frameMax) : frame;
            }
        }
        return -1.0f;
    }

    void captureDeform(State& rState, J3DModel* pModel, ModelEntry& rEntry) {
        if (pModel->mDeformData == nullptr) {
            rEntry.deformTick = kInvalidTick;
            rEntry.deformPrevTick = kInvalidTick;
            return;
        }

        J3DVertexBuffer* pBuffer = pModel->getVertexBuffer();
        J3DVertexData* pVtx = pBuffer->getVertexData();
        const float* pPos = static_cast<const float*>(pBuffer->getCurrentVtxPos());
        const float* pNrm = static_cast<const float*>(pBuffer->getCurrentVtxNrm());
        const size_t posCount = pPos != nullptr && pVtx->getVtxPosType() == GX_F32 ? static_cast<size_t>(pVtx->getVtxNum()) * 3 : 0;
        const size_t nrmCount = pNrm != nullptr && pVtx->getVtxNrmType() == GX_F32 ? static_cast<size_t>(pVtx->getNrmNum()) * 3 : 0;

        const uint32_t tick = rState.tick;
        const bool sameLayout = rEntry.curPos.size() == posCount && rEntry.curNrm.size() == nrmCount;
        const bool advance = rEntry.deformTick + 1 == tick && sameLayout;
        const bool keepPrev = rEntry.deformTick == tick && sameLayout;

        const float frame = deformAnmFrame(pModel);

        if (advance) {
            rEntry.prevPos.swap(rEntry.curPos);
            rEntry.prevNrm.swap(rEntry.curNrm);
            rEntry.deformPrevTick = rEntry.deformTick;
            rEntry.deformPrevFrame = rEntry.deformFrame;
            rEntry.deformSnap = frame >= 0.0f && rEntry.deformPrevFrame >= 0.0f && frame < rEntry.deformPrevFrame - 0.5f;
        } else if (!keepPrev) {
            rEntry.deformPrevFrame = -1.0f;
            rEntry.deformSnap = false;
            rEntry.prevPos.clear();
            rEntry.prevNrm.clear();
            rEntry.deformPrevTick = kInvalidTick;
        }

        rEntry.deformFrame = frame;
        rEntry.curPos.assign(pPos, pPos + posCount);
        rEntry.curNrm.assign(pNrm, pNrm + nrmCount);
        rEntry.deformTick = tick;
    }

    void applyInterpolatedDeform(State& rState, J3DModel* pModel, const ModelEntry& rEntry, float alpha) {
        const uint32_t tick = rState.tick;
        if (pModel->mDeformData == nullptr || rEntry.deformSnap || rEntry.deformTick != tick || rEntry.deformPrevTick + 1 != tick) {
            return;
        }

        J3DVertexBuffer* pBuffer = pModel->getVertexBuffer();
        DeformBackup backup = {pModel, pBuffer->getCurrentVtxPos(), pBuffer->getCurrentVtxNrm()};
        bool changed = false;

        if (!rEntry.curPos.empty() && rEntry.curPos.size() * sizeof(float) <= kMaxTrackedArrayBytes && rEntry.prevPos.size() == rEntry.curPos.size() &&
            std::memcmp(rEntry.prevPos.data(), rEntry.curPos.data(), rEntry.curPos.size() * sizeof(float)) != 0) {
            float* pOut = static_cast<float*>(frameScratch(static_cast<unsigned>(rEntry.curPos.size() * sizeof(float))));
            for (size_t i = 0; i < rEntry.curPos.size(); i++) {
                pOut[i] = rEntry.prevPos[i] + (rEntry.curPos[i] - rEntry.prevPos[i]) * alpha;
            }
            DCStoreRange(pOut, static_cast<u32>(rEntry.curPos.size() * sizeof(float)));
            pBuffer->setCurrentVtxPos(pOut);
            changed = true;
        }

        if (!rEntry.curNrm.empty() && rEntry.curNrm.size() * sizeof(float) <= kMaxTrackedArrayBytes && rEntry.prevNrm.size() == rEntry.curNrm.size() &&
            std::memcmp(rEntry.prevNrm.data(), rEntry.curNrm.data(), rEntry.curNrm.size() * sizeof(float)) != 0) {
            float* pOut = static_cast<float*>(frameScratch(static_cast<unsigned>(rEntry.curNrm.size() * sizeof(float))));
            for (size_t i = 0; i < rEntry.curNrm.size(); i++) {
                pOut[i] = rEntry.prevNrm[i] + (rEntry.curNrm[i] - rEntry.prevNrm[i]) * alpha;
            }
            DCStoreRange(pOut, static_cast<u32>(rEntry.curNrm.size() * sizeof(float)));
            pBuffer->setCurrentVtxNrm(pOut);
            changed = true;
        }

        if (changed) {
            rState.model.deformed.push_back(backup);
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
            const Xform& rPrev = rEntry.prev[i];
            const Xform& rCur = rEntry.cur[i];
            if (turnedTooFar(rPrev, rCur)) {
                std::memcpy(tmp, rCur.m, sizeof(tmp));
                for (int axis = 3; axis < 12; axis += 4) {
                    tmp[axis] = rPrev.m[axis] + (rCur.m[axis] - rPrev.m[axis]) * alpha;
                }
            } else {
                lerpXform(rPrev, rCur, alpha, tmp);
            }
            std::memcpy(pModel->mMtxBuffer->mpAnmMtx[i], tmp, sizeof(Mtx));
        }
        if (rEntry.evlpNum > 0) {
            pModel->calcWeightEnvelopeMtx();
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

    std::vector<J3DModel*> bound;

    auto drawModel = [&](J3DModel* pModel, ModelEntry& rEntry) {
        applyInterpolatedTexMtx(rState, pModel, rEntry.materials, pCamera, rEntry.mainView);

        const bool pose = rEntry.poseOk && rEntry.curTick == tick && rEntry.prevTick + 1 == tick && !rEntry.jump;
        if (!pose && !cameraInterp) {
            return;
        }

        if (pose) {
            applyInterpolatedPose(pModel, rEntry, alpha);
            applyInterpolatedDeform(rState, pModel, rEntry, alpha);
            rState.model.posed.push_back(pModel);
        }

        if (rEntry.bindTick == tick) {
            for (const JointBinding& rBinding : rEntry.bindings) {
                if (rBinding.pSrc != nullptr && rBinding.pSrc->mMtxBuffer != nullptr && rBinding.pSrc->mMtxBuffer->mpAnmMtx != nullptr) {
                    std::memcpy(pModel->mMtxBuffer->mpAnmMtx[rBinding.dstJoint], rBinding.pSrc->mMtxBuffer->mpAnmMtx[rBinding.srcJoint], sizeof(Mtx));
                }
            }
        }

        pModel->mMtxBuffer->swapDrawMtx();
        pModel->mMtxBuffer->swapNrmMtx();
        pModel->viewCalc();
    };

    for (J3DModel* pModel : rState.model.viewed) {
        auto it = rState.model.entries.find(pModel);
        if (it == rState.model.entries.end()) {
            continue;
        }

        ModelEntry& rEntry = it->second;
        if (rEntry.viewTick != tick) {
            continue;
        }

        if (rEntry.bindTick == tick) {
            bound.push_back(pModel);
            continue;
        }

        drawModel(pModel, rEntry);
    }

    for (J3DModel* pModel : bound) {
        drawModel(pModel, rState.model.entries.find(pModel)->second);
    }
}

void restoreModels(State& rState) {
    for (const DeformBackup& rBackup : rState.model.deformed) {
        J3DVertexBuffer* pBuffer = rBackup.pModel->getVertexBuffer();
        pBuffer->setCurrentVtxPos(rBackup.pPos);
        pBuffer->setCurrentVtxNrm(rBackup.pNrm);
    }
    rState.model.deformed.clear();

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
                rState.matrix.tracked.erase(ownerKey(pModel, &pTexMtx->getMtx()[0][0]));
            }
        }
        for (u32 j = 0; j < 4; j++) {
            rState.tex.colors.erase(ownerKey(pModel, pMaterial->getTevColor(j)));
            rState.tex.colors.erase(ownerKey(pModel, pMaterial->getTevKColor(j)));
        }
        for (u32 j = 0; j < 2; j++) {
            rState.tex.colors.erase(ownerKey(pModel, pMaterial->getMatColor(j)));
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
    rEntry.shapeA = pShapeA;
    rEntry.shapeB = pShapeB;
}

void bindModelJoint(J3DModel* pDst, unsigned dstJoint, J3DModel* pSrc, unsigned srcJoint) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    ModelEntry& rEntry = rState.model.entries[pDst];
    if (rEntry.bindTick != rState.tick) {
        rEntry.bindings.clear();
        rEntry.bindTick = rState.tick;
    }
    rEntry.bindings.push_back({pSrc, static_cast<uint16_t>(srcJoint), static_cast<uint16_t>(dstJoint)});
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

    rEntry.mainView = isMainView(findCamera());
    rEntry.poseOk = canInterpolatePose(pModel);
    if (rEntry.poseOk) {
        capturePose(rState, pModel, rEntry);
        captureDeform(rState, pModel, rEntry);
    } else {
        rEntry.curTick = kInvalidTick;
        rEntry.prevTick = kInvalidTick;
    }

    if (rEntry.viewTick != tick) {
        captureMaterials(pModel, rEntry.materials);
        rEntry.viewTick = tick;
        rState.model.viewed.push_back(pModel);
    }
}

namespace {

    ModelEntry* poseEntry(State& rState, J3DModel* pModel) {
        auto it = rState.model.entries.find(pModel);
        if (it == rState.model.entries.end()) {
            return nullptr;
        }

        ModelEntry& rEntry = it->second;
        const uint32_t tick = rState.tick;
        if (!rEntry.poseOk || rEntry.jump || rEntry.curTick != tick || rEntry.prevTick + 1 != tick || rEntry.prev.size() != rEntry.cur.size()) {
            return nullptr;
        }
        return &rEntry;
    }

}  // namespace

bool shadowPoseBegin(J3DModel* const* ppModels, unsigned count, float halfSize, float* pShift) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.inDraw || count == 0) {
        return false;
    }

    ModelEntry* pLead = poseEntry(rState, ppModels[0]);
    if (pLead == nullptr) {
        return false;
    }

    float offset = 0.0f;
    const size_t indices[2] = {0, pLead->cur.size() - 1};
    for (size_t index : indices) {
        offset = std::max(offset, static_cast<float>(std::sqrt(translationDistSq(pLead->prev[index], pLead->cur[index]))));
    }
    offset *= 1.0f - rState.drawAlpha;
    if (offset <= halfSize * 0.25f) {
        return false;
    }

    const size_t lead = pLead->jointNum > 0 ? 0 : pLead->cur.size() - 1;
    const float back = 1.0f - rState.drawAlpha;
    pShift[0] = (pLead->prev[lead].m[3] - pLead->cur[lead].m[3]) * back;
    pShift[1] = (pLead->prev[lead].m[7] - pLead->cur[lead].m[7]) * back;
    pShift[2] = (pLead->prev[lead].m[11] - pLead->cur[lead].m[11]) * back;

    for (unsigned i = 0; i < count; i++) {
        if (ModelEntry* pEntry = poseEntry(rState, ppModels[i])) {
            writePose(ppModels[i], *pEntry);
        }
    }
    return true;
}

void shadowPoseEnd(J3DModel* const* ppModels, unsigned count) {
    State& rState = state();
    for (unsigned i = 0; i < count; i++) {
        if (ModelEntry* pEntry = poseEntry(rState, ppModels[i])) {
            applyInterpolatedPose(ppModels[i], *pEntry, rState.drawAlpha);
        }
    }
}

}  // namespace cr::interp
