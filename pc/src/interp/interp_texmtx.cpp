#include "interp_internal.hpp"

namespace cr::interp::detail {

namespace {

    bool usesDiffDisplayList(J3DModel* pModel) {
        J3DModelData* pData = pModel->mModelData;
        return pData->getMaterialNum() != 0 && pData->getMaterialNodePointer(0)->getSharedDisplayListObj() != nullptr && !pData->isLocked();
    }

    void rebuildDiff(J3DModel* pModel) {
        j3dSys.setModel(pModel);
        pModel->mModelData->syncJ3DSysFlags();
        pModel->diff();
    }

    bool rebuildMaterialDL(J3DModel* pModel, u16 index) {
        J3DMatPacket* pPacket = pModel->getMatPacket(index);
        if (pPacket == nullptr || pPacket->getDisplayListObj() == nullptr) {
            return false;
        }

        j3dSys.setModel(pModel);
        j3dSys.setTexture(pModel->mModelData->getTexture());
        pModel->mModelData->syncJ3DSysFlags();
        const bool wasLocked = pPacket->isLocked();
        pPacket->unlock();
        j3dSys.setMatPacket(pPacket);
        pModel->mModelData->getMaterialNodePointer(index)->makeDisplayList();
        if (wasLocked) {
            pPacket->lock();
        }
        return true;
    }

    bool isWaterMaterial(J3DModel* pModel, u16 index) {
        const char* name = pModel->mModelData->getMaterialName()->getName(index);
        return name[3] == 'M' && name[4] == 'A' && (std::memcmp(&name[3], "MA10", 4) == 0 || std::memcmp(&name[3], "MA02", 4) == 0);
    }

    bool isCloudShadowMaterial(J3DModel* pModel, u16 index) {
        const char* name = pModel->mModelData->getMaterialName()->getName(index);
        return name[3] == 'M' && name[4] == 'A' && ((name[5] == '0' && (name[6] == '0' || name[6] == '1')) || (name[5] == '1' && name[6] == '6'));
    }

    void backupTexMtx(State& rState, J3DTexMtx* pTexMtx) {
        TexMtxBackup backup;
        backup.pTexMtx = pTexMtx;
        std::memcpy(backup.mtx, &pTexMtx->getMtx()[0][0], sizeof(backup.mtx));
        rState.tex.backups.push_back(backup);
    }

    void overrideWaterSrt(State& rState, J3DTexMtxInfo& rInfo) {
        InfoBackup backup;
        backup.pInfo = &rInfo;
        backup.srt = rInfo.mSRT;
        std::memcpy(backup.effect, rInfo.mEffectMtx, sizeof(backup.effect));
        rState.tex.infoBackups.push_back(backup);

        const J3DTextureSRTInfo& rSrt = rInfo.mSRT;
        const float srtCur[5] = {rSrt.mScaleX, rSrt.mScaleY, static_cast<float>(rSrt.mRotation), rSrt.mTranslationX, rSrt.mTranslationY};
        float srtOut[5];
        const float* pSrt = resolveTexSrt(&rInfo, srtCur, srtOut);
        rInfo.mSRT.mScaleX = pSrt[0];
        rInfo.mSRT.mScaleY = pSrt[1];
        rInfo.mSRT.mRotation = static_cast<s16>(static_cast<s32>(pSrt[2]));
        rInfo.mSRT.mTranslationX = pSrt[3];
        rInfo.mSRT.mTranslationY = pSrt[4];
    }

    bool applyWaterMaterial(State& rState, J3DModel* pModel, u16 index) {
        J3DMaterial* pMaterial = pModel->mModelData->getMaterialNodePointer(index);
        J3DTexMtx* pWaterMtx = pMaterial->getTexMtx(0);
        if (pWaterMtx == nullptr || pMaterial->getTexGenNum() == 0 || !isWaterMaterial(pModel, index)) {
            return false;
        }

        J3DModelData* pData = pModel->mModelData;
        for (u16 s = 0; s < pData->getShapeNum(); s++) {
            J3DTexMtxObj* pObj = pModel->getShapePacket(s)->getTexMtxObj();
            if (pData->getShapeNodePointer(s)->getMaterial() == pMaterial && pObj != nullptr && pObj->getNumTexMtx() != 0) {
                rState.tex.waterMtx.insert(&pObj->getMtx(0));
            }
        }

        backupTexMtx(rState, pWaterMtx);
        overrideWaterSrt(rState, pWaterMtx->getTexMtxInfo());

        MtxP anmMtx = pModel->getAnmMtx(pMaterial->getJoint()->getJntNo());
        if (j3dSys.checkFlag(0x40000000)) {
            pMaterial->getTexGenBlock()->calcPostTexMtx(anmMtx);
        } else {
            pMaterial->getTexGenBlock()->calc(anmMtx);
        }
        return true;
    }

    bool applyCloudShadowMaterial(State& rState, J3DModel* pModel, u16 index) {
        J3DMaterial* pMaterial = pModel->mModelData->getMaterialNodePointer(index);
        J3DTexMtx* pScrollMtx = pMaterial->getTexMtx(1);
        if (pScrollMtx == nullptr || pMaterial->getTexGenNum() < 2 || !isCloudShadowMaterial(pModel, index)) {
            return false;
        }

        J3DModelData* pData = pModel->mModelData;
        for (u16 s = 0; s < pData->getShapeNum(); s++) {
            J3DTexMtxObj* pObj = pModel->getShapePacket(s)->getTexMtxObj();
            if (pData->getShapeNodePointer(s)->getMaterial() == pMaterial && pObj != nullptr && pObj->getNumTexMtx() > 1) {
                rState.tex.waterMtx.insert(&pObj->getMtx(1));
            }
        }

        backupTexMtx(rState, pScrollMtx);
        overrideWaterSrt(rState, pScrollMtx->getTexMtxInfo());

        MtxP anmMtx = pModel->getAnmMtx(pMaterial->getJoint()->getJntNo());
        if (j3dSys.checkFlag(0x40000000)) {
            pMaterial->getTexGenBlock()->calcPostTexMtx(anmMtx);
        } else {
            pMaterial->getTexGenBlock()->calc(anmMtx);
        }
        return true;
    }

    constexpr float kColorJumpDelta = 160.0f;

    bool lerpColor(State& rState, void* pColor, bool wide) {
        float cur[4];
        if (wide) {
            const J3DGXColorS10* pWide = static_cast<J3DGXColorS10*>(pColor);
            cur[0] = pWide->r;
            cur[1] = pWide->g;
            cur[2] = pWide->b;
            cur[3] = pWide->a;
        } else {
            const J3DGXColor* pByte = static_cast<J3DGXColor*>(pColor);
            cur[0] = pByte->r;
            cur[1] = pByte->g;
            cur[2] = pByte->b;
            cur[3] = pByte->a;
        }

        Tracked<4>& rEntry = rState.tex.colors[pColor];
        const bool steady = advance(rEntry, cur, rState.tick);
        if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
            return false;
        }

        float out[4];
        for (int i = 0; i < 4; i++) {
            const float delta = rEntry.cur[i] - rEntry.prev[i];
            if (std::fabs(delta) > kColorJumpDelta) {
                return false;
            }
            out[i] = rEntry.prev[i] + delta * rState.drawAlpha;
        }

        ColorBackup backup;
        backup.pColor = pColor;
        backup.wide = wide;
        for (int i = 0; i < 4; i++) {
            backup.value[i] = static_cast<s16>(cur[i]);
        }
        rState.tex.colorBackups.push_back(backup);

        if (wide) {
            J3DGXColorS10* pWide = static_cast<J3DGXColorS10*>(pColor);
            pWide->r = static_cast<s16>(std::lround(out[0]));
            pWide->g = static_cast<s16>(std::lround(out[1]));
            pWide->b = static_cast<s16>(std::lround(out[2]));
            pWide->a = static_cast<s16>(std::lround(out[3]));
        } else {
            J3DGXColor* pByte = static_cast<J3DGXColor*>(pColor);
            pByte->r = static_cast<u8>(std::lround(out[0]));
            pByte->g = static_cast<u8>(std::lround(out[1]));
            pByte->b = static_cast<u8>(std::lround(out[2]));
            pByte->a = static_cast<u8>(std::lround(out[3]));
        }
        return true;
    }

    bool lerpLightPosition(State& rState, J3DLightInfo* pInfo, const Mtx tickView, const Mtx invTickView, const Mtx drawView) {
        Vec world;
        cMtx_multVec(invTickView, &pInfo->mLightPosition, &world);
        const float cur[3] = {world.x, world.y, world.z};

        Tracked<3>& rEntry = rState.tex.lights[pInfo];
        const bool steady = advance(rEntry, cur, rState.tick);
        if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
            return false;
        }

        float distSq = 0.0f;
        Vec lerped;
        float* pOut = &lerped.x;
        for (int i = 0; i < 3; i++) {
            const float delta = rEntry.cur[i] - rEntry.prev[i];
            distSq += delta * delta;
            pOut[i] = rEntry.prev[i] + delta * rState.drawAlpha;
        }
        if (distSq > kLightJumpDist * kLightJumpDist) {
            return false;
        }

        LightBackup backup;
        backup.pInfo = pInfo;
        backup.position = pInfo->mLightPosition;
        backup.color = pInfo->mColor;
        backup.distAtten = pInfo->mDistAtten;
        rState.tex.lightBackups.push_back(backup);

        cMtx_multVec(drawView, &lerped, &pInfo->mLightPosition);
        return true;
    }

    bool lerpLightAttrs(State& rState, J3DLightInfo* pInfo) {
        const float cur[7] = {static_cast<float>(pInfo->mColor.r), static_cast<float>(pInfo->mColor.g), static_cast<float>(pInfo->mColor.b),
                              static_cast<float>(pInfo->mColor.a), pInfo->mDistAtten.x, pInfo->mDistAtten.y, pInfo->mDistAtten.z};

        Tracked<7>& rEntry = rState.tex.lightAttrs[pInfo];
        const bool steady = advance(rEntry, cur, rState.tick);
        if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
            return false;
        }

        for (int i = 0; i < 4; i++) {
            if (std::fabs(rEntry.cur[i] - rEntry.prev[i]) > kColorJumpDelta) {
                return false;
            }
        }

        float out[7];
        for (int i = 0; i < 7; i++) {
            out[i] = rEntry.prev[i] + (rEntry.cur[i] - rEntry.prev[i]) * rState.drawAlpha;
        }

        LightBackup backup;
        backup.pInfo = pInfo;
        backup.position = pInfo->mLightPosition;
        backup.color = pInfo->mColor;
        backup.distAtten = pInfo->mDistAtten;
        rState.tex.lightBackups.push_back(backup);

        pInfo->mColor.r = static_cast<u8>(std::lround(out[0]));
        pInfo->mColor.g = static_cast<u8>(std::lround(out[1]));
        pInfo->mColor.b = static_cast<u8>(std::lround(out[2]));
        pInfo->mColor.a = static_cast<u8>(std::lround(out[3]));
        pInfo->mDistAtten.x = out[4];
        pInfo->mDistAtten.y = out[5];
        pInfo->mDistAtten.z = out[6];
        return true;
    }

    bool lerpMaterialLights(State& rState, J3DMaterial* pMaterial, camera_process_class* pCamera) {
        if (pCamera == nullptr || pMaterial->getColorBlock() == nullptr) {
            return false;
        }

        Mtx tickView;
        std::memcpy(tickView, rState.camera.applied ? rState.camera.backup.viewMtx : pCamera->view.viewMtx, sizeof(Mtx));
        Mtx invTickView;
        cMtx_inverse(tickView, invTickView);

        bool changed = false;
        for (u32 i = 0; i < 8; i++) {
            J3DLightObj* pLight = pMaterial->getColorBlock()->getLight(i);
            if (pLight != nullptr) {
                changed |= lerpLightPosition(rState, pLight->getLightInfo(), tickView, invTickView, pCamera->view.viewMtx);
                changed |= lerpLightAttrs(rState, pLight->getLightInfo());
            }
        }
        return changed;
    }

    bool lerpMaterialColors(State& rState, J3DMaterial* pMaterial) {
        bool changed = false;
        for (u32 i = 0; i < 4; i++) {
            if (J3DGXColorS10* pColor = pMaterial->getTevColor(i)) {
                changed |= lerpColor(rState, pColor, true);
            }
            if (J3DGXColor* pColor = pMaterial->getTevKColor(i)) {
                changed |= lerpColor(rState, pColor, false);
            }
        }
        for (u32 i = 0; i < 2; i++) {
            if (J3DGXColor* pColor = pMaterial->getMatColor(i)) {
                changed |= lerpColor(rState, pColor, false);
            }
        }
        return changed;
    }

    bool lerpMaterialTexMtx(State& rState, J3DMaterial* pMaterial, bool skipFirst, bool skipSecond) {
        bool changed = false;
        const u32 texGenNum = pMaterial->getTexGenNum();
        for (u32 j = skipFirst ? 1 : 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx == nullptr || (skipSecond && j == 1)) {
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

}  // namespace

void applyInterpolatedTexMtx(State& rState, J3DModel* pModel, camera_process_class* pCamera) {
    const bool diff = usesDiffDisplayList(pModel);
    J3DModelData* pData = pModel->mModelData;
    j3dSys.setModel(pModel);
    pData->syncJ3DSysFlags();

    bool changed = false;
    std::vector<u16> changedMaterials;
    for (u16 i = 0; i < pData->getMaterialNum(); i++) {
        J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
        bool materialChanged = false;
        const bool water = applyWaterMaterial(rState, pModel, i);
        const bool cloudShadow = !water && applyCloudShadowMaterial(rState, pModel, i);
        if (water || cloudShadow) {
            materialChanged = true;
        }
        if (lerpMaterialTexMtx(rState, pMaterial, water, cloudShadow)) {
            materialChanged = true;
        }
        if (lerpMaterialColors(rState, pMaterial)) {
            materialChanged = true;
        }
        if (lerpMaterialLights(rState, pMaterial, pCamera)) {
            materialChanged = true;
        }

        if (materialChanged) {
            changed = true;
            changedMaterials.push_back(i);
        }
    }

    if (!changed) {
        return;
    }

    if (diff) {
        rebuildDiff(pModel);
        rState.tex.posed.push_back(pModel);
        return;
    }

    for (u16 index : changedMaterials) {
        if (rebuildMaterialDL(pModel, index)) {
            rState.tex.rebuilt.push_back({pModel, index});
        }
    }
}

void restoreTexMtx(State& rState) {
    for (const TexMtxBackup& rBackup : rState.tex.backups) {
        std::memcpy(&rBackup.pTexMtx->getMtx()[0][0], rBackup.mtx, sizeof(rBackup.mtx));
    }
    rState.tex.backups.clear();

    for (const InfoBackup& rBackup : rState.tex.infoBackups) {
        rBackup.pInfo->mSRT = rBackup.srt;
        std::memcpy(rBackup.pInfo->mEffectMtx, rBackup.effect, sizeof(rBackup.effect));
    }
    rState.tex.infoBackups.clear();
    rState.tex.waterMtx.clear();

    for (const ColorBackup& rBackup : rState.tex.colorBackups) {
        if (rBackup.wide) {
            J3DGXColorS10* pWide = static_cast<J3DGXColorS10*>(rBackup.pColor);
            pWide->r = rBackup.value[0];
            pWide->g = rBackup.value[1];
            pWide->b = rBackup.value[2];
            pWide->a = rBackup.value[3];
        } else {
            J3DGXColor* pByte = static_cast<J3DGXColor*>(rBackup.pColor);
            pByte->r = static_cast<u8>(rBackup.value[0]);
            pByte->g = static_cast<u8>(rBackup.value[1]);
            pByte->b = static_cast<u8>(rBackup.value[2]);
            pByte->a = static_cast<u8>(rBackup.value[3]);
        }
    }
    rState.tex.colorBackups.clear();

    for (auto it = rState.tex.lightBackups.rbegin(); it != rState.tex.lightBackups.rend(); ++it) {
        it->pInfo->mLightPosition = it->position;
        it->pInfo->mColor = it->color;
        it->pInfo->mDistAtten = it->distAtten;
    }
    rState.tex.lightBackups.clear();

    for (J3DModel* pModel : rState.tex.posed) {
        rebuildDiff(pModel);
    }
    rState.tex.posed.clear();

    for (const MaterialRebuild& rRebuild : rState.tex.rebuilt) {
        rebuildMaterialDL(rRebuild.pModel, rRebuild.index);
    }
    rState.tex.rebuilt.clear();
}

}  // namespace cr::interp::detail

namespace cr::interp {

using namespace detail;

void loadTexMtxImm(const float mtx[3][4], unsigned int id, int type) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || type != GX_MTX3x4 || rState.tex.waterMtx.count(mtx) != 0) {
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

    MtxEntry& rEntry = rState.matrix.tracked[pMtx];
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

    SrtEntry& rEntry = rState.tex.srts[pKey];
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

}  // namespace cr::interp
