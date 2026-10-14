#include "interp_internal.hpp"

namespace cr::interp::detail {

namespace {

    bool usesDiffDisplayList(J3DModel* pModel) {
        J3DModelData* pData = pModel->mModelData;
        return pData->getMaterialNum() != 0 && pData->getMaterialNodePointer(0)->getSharedDisplayListObj() != nullptr && !pData->isLocked();
    }

    void backupDisplayList(State& rState, J3DDisplayListObj* pObj) {
        for (const DisplayListBackup& rBackup : rState.tex.dlBackups) {
            if (rBackup.pObj == pObj) {
                return;
            }
        }

        DisplayListBackup backup;
        backup.pObj = pObj;
        backup.pBuffer = pObj->mpDisplayList[0];
        backup.size = pObj->mSize;
        const u8* pBytes = static_cast<const u8*>(pObj->mpDisplayList[0]);
        backup.bytes.assign(pBytes, pBytes + pObj->mSize);
        rState.tex.dlBackups.push_back(std::move(backup));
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

    const void* ownerKey(const void* pOwner, const void* pData) {
        return reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(pOwner) * 1469598103ull + reinterpret_cast<uintptr_t>(pData));
    }

    bool lerpColor(State& rState, const void* pOwner, void* pColor, bool wide) {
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

        Tracked<4>& rEntry = rState.tex.colors[ownerKey(pOwner, pColor)];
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

    bool lerpLightPosition(State& rState, const void* pOwner, J3DLightInfo* pInfo, const Mtx tickView, const Mtx invTickView, const Mtx drawView) {
        Vec world;
        cMtx_multVec(invTickView, &pInfo->mLightPosition, &world);
        const float cur[3] = {world.x, world.y, world.z};

        Tracked<3>& rEntry = rState.tex.lights[ownerKey(pOwner, pInfo)];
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

    bool lerpLightAttrs(State& rState, const void* pOwner, J3DLightInfo* pInfo) {
        const float cur[7] = {static_cast<float>(pInfo->mColor.r), static_cast<float>(pInfo->mColor.g), static_cast<float>(pInfo->mColor.b),
                              static_cast<float>(pInfo->mColor.a), pInfo->mDistAtten.x, pInfo->mDistAtten.y, pInfo->mDistAtten.z};

        Tracked<7>& rEntry = rState.tex.lightAttrs[ownerKey(pOwner, pInfo)];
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

    bool lerpMaterialLights(State& rState, const void* pOwner, J3DMaterial* pMaterial, camera_process_class* pCamera) {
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
                changed |= lerpLightPosition(rState, pOwner, pLight->getLightInfo(), tickView, invTickView, pCamera->view.viewMtx);
                changed |= lerpLightAttrs(rState, pOwner, pLight->getLightInfo());
            }
        }
        return changed;
    }

    bool lerpMaterialColors(State& rState, const void* pOwner, J3DMaterial* pMaterial) {
        bool changed = false;
        for (u32 i = 0; i < 4; i++) {
            if (J3DGXColorS10* pColor = pMaterial->getTevColor(i)) {
                changed |= lerpColor(rState, pOwner, pColor, true);
            }
            if (J3DGXColor* pColor = pMaterial->getTevKColor(i)) {
                changed |= lerpColor(rState, pOwner, pColor, false);
            }
        }
        for (u32 i = 0; i < 2; i++) {
            if (J3DGXColor* pColor = pMaterial->getMatColor(i)) {
                changed |= lerpColor(rState, pOwner, pColor, false);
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

void captureMaterials(J3DModel* pModel, std::vector<MaterialSnapshot>& rOut) {
    J3DModelData* pData = pModel->mModelData;
    rOut.assign(pData->getMaterialNum(), MaterialSnapshot());
    for (u16 i = 0; i < pData->getMaterialNum(); i++) {
        J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
        MaterialSnapshot& rSnap = rOut[i];
        for (u32 j = 0; j < 4; j++) {
            if (J3DGXColorS10* pColor = pMaterial->getTevColor(j)) {
                rSnap.tevPresent[j] = true;
                rSnap.tev[j][0] = pColor->r;
                rSnap.tev[j][1] = pColor->g;
                rSnap.tev[j][2] = pColor->b;
                rSnap.tev[j][3] = pColor->a;
            }
            if (J3DGXColor* pColor = pMaterial->getTevKColor(j)) {
                rSnap.kPresent[j] = true;
                rSnap.k[j][0] = pColor->r;
                rSnap.k[j][1] = pColor->g;
                rSnap.k[j][2] = pColor->b;
                rSnap.k[j][3] = pColor->a;
            }
        }
        for (u32 j = 0; j < 2; j++) {
            if (J3DGXColor* pColor = pMaterial->getMatColor(j)) {
                rSnap.matPresent[j] = true;
                rSnap.mat[j][0] = pColor->r;
                rSnap.mat[j][1] = pColor->g;
                rSnap.mat[j][2] = pColor->b;
                rSnap.mat[j][3] = pColor->a;
            }
        }
    }
}

namespace {

void loadSnapshot(State& rState, J3DModel* pModel, const std::vector<MaterialSnapshot>& rSnapshot) {
    J3DModelData* pData = pModel->mModelData;
    if (rSnapshot.size() != pData->getMaterialNum()) {
        return;
    }

    for (u16 i = 0; i < pData->getMaterialNum(); i++) {
        J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
        const MaterialSnapshot& rSnap = rSnapshot[i];
        for (u32 j = 0; j < 4; j++) {
            if (J3DGXColorS10* pColor = pMaterial->getTevColor(j)) {
                if (rSnap.tevPresent[j]) {
                    ColorBackup backup;
                    backup.pColor = pColor;
                    backup.wide = true;
                    backup.value[0] = pColor->r;
                    backup.value[1] = pColor->g;
                    backup.value[2] = pColor->b;
                    backup.value[3] = pColor->a;
                    rState.tex.colorBackups.push_back(backup);
                    pColor->r = rSnap.tev[j][0];
                    pColor->g = rSnap.tev[j][1];
                    pColor->b = rSnap.tev[j][2];
                    pColor->a = rSnap.tev[j][3];
                }
            }
            if (J3DGXColor* pColor = pMaterial->getTevKColor(j)) {
                if (rSnap.kPresent[j]) {
                    ColorBackup backup;
                    backup.pColor = pColor;
                    backup.wide = false;
                    backup.value[0] = pColor->r;
                    backup.value[1] = pColor->g;
                    backup.value[2] = pColor->b;
                    backup.value[3] = pColor->a;
                    rState.tex.colorBackups.push_back(backup);
                    pColor->r = rSnap.k[j][0];
                    pColor->g = rSnap.k[j][1];
                    pColor->b = rSnap.k[j][2];
                    pColor->a = rSnap.k[j][3];
                }
            }
        }
        for (u32 j = 0; j < 2; j++) {
            if (J3DGXColor* pColor = pMaterial->getMatColor(j)) {
                if (rSnap.matPresent[j]) {
                    ColorBackup backup;
                    backup.pColor = pColor;
                    backup.wide = false;
                    backup.value[0] = pColor->r;
                    backup.value[1] = pColor->g;
                    backup.value[2] = pColor->b;
                    backup.value[3] = pColor->a;
                    rState.tex.colorBackups.push_back(backup);
                    pColor->r = rSnap.mat[j][0];
                    pColor->g = rSnap.mat[j][1];
                    pColor->b = rSnap.mat[j][2];
                    pColor->a = rSnap.mat[j][3];
                }
            }
        }
    }
}

}  // namespace

void applyInterpolatedTexMtx(State& rState, J3DModel* pModel, const std::vector<MaterialSnapshot>& rSnapshot, camera_process_class* pCamera) {
    loadSnapshot(rState, pModel, rSnapshot);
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
        if (lerpMaterialColors(rState, pModel, pMaterial)) {
            materialChanged = true;
        }
        if (lerpMaterialLights(rState, pModel, pMaterial, pCamera)) {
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
        for (u16 i = 0; i < pData->getMaterialNum(); i++) {
            J3DMatPacket* pPacket = pModel->getMatPacket(i);
            if (pPacket != nullptr && pPacket->getDisplayListObj() != nullptr) {
                backupDisplayList(rState, pPacket->getDisplayListObj());
            }
        }
        rebuildDiff(pModel);
        return;
    }

    for (u16 index : changedMaterials) {
        J3DMatPacket* pPacket = pModel->getMatPacket(index);
        if (pPacket != nullptr && pPacket->getDisplayListObj() != nullptr) {
            backupDisplayList(rState, pPacket->getDisplayListObj());
            rebuildMaterialDL(pModel, index);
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

    for (auto it = rState.tex.colorBackups.rbegin(); it != rState.tex.colorBackups.rend(); ++it) {
        const ColorBackup& rBackup = *it;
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

    for (DisplayListBackup& rBackup : rState.tex.dlBackups) {
        J3DDisplayListObj* pObj = rBackup.pObj;
        if (pObj->mpDisplayList[0] != rBackup.pBuffer) {
            pObj->swapBuffer();
        }
        std::memcpy(pObj->mpDisplayList[0], rBackup.bytes.data(), rBackup.bytes.size());
        pObj->mSize = rBackup.size;
        DCStoreRange(pObj->mpDisplayList[0], rBackup.size);
    }
    rState.tex.dlBackups.clear();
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
