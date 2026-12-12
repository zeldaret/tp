#include "interp_internal.hpp"

#include "cr/shims/j3d.hpp"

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
        if (std::strncmp(name, "mat_nsBarrier", 13) == 0) {
            return true;
        }
        return name[3] == 'M' && name[4] == 'A' && (std::memcmp(&name[3], "MA10", 4) == 0 || std::memcmp(&name[3], "MA02", 4) == 0);
    }

    bool isCloudShadowMaterial(J3DModel* pModel, u16 index) {
        const char* name = pModel->mModelData->getMaterialName()->getName(index);
        return name[3] == 'M' && name[4] == 'A' && ((name[5] == '0' && (name[6] == '0' || name[6] == '1')) || (name[5] == '1' && name[6] == '6'));
    }

    void backupTexMtx(State& rState, J3DTexMtx* pTexMtx) {
        for (const TexMtxBackup& rBackup : rState.tex.backups) {
            if (rBackup.pTexMtx == pTexMtx) {
                return;
            }
        }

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

    void overrideWaterProjection(State& rState, J3DModel* pModel, u16 index, J3DTexMtxInfo& rInfo) {
        const char* name = pModel->mModelData->getMaterialName()->getName(index);
        if (!rState.camera.applied || std::memcmp(&name[3], "MA10", 4) != 0 && std::memcmp(&name[3], "MA02", 4) != 0) {
            return;
        }

        camera_process_class* pCamera = findCamera();
        if (pCamera == nullptr || pCamera->view.fovy == rState.camera.backup.fovy) {
            return;
        }

        Mtx effect;
        if (name[6] == '2') {
            cr::j3d::waterProjTexMtx(effect, pCamera->view.projMtx, 1.0f, 1.0f, -0.01f, 0.0f);
        } else {
            cr::j3d::waterProjTexMtx(effect, pCamera->view.projMtx, 0.49f, -0.49f, 0.5f, 0.5f);
        }
#if WIDESCREEN_SUPPORT
        mDoGph_gInf_c::setWideZoomLightProjection(effect);
#endif
        rInfo.setEffectMtx(effect);
    }

    void relightMaterial(State& rState, J3DMaterial* pMaterial, const Mtx& rXform) {
        J3DColorBlock* pBlock = pMaterial->getColorBlock();
        if (pBlock == nullptr) {
            return;
        }

        for (u32 i = 0; i < 8; i++) {
            J3DLightObj* pLight = pBlock->getLight(i);
            if (pLight == nullptr) {
                continue;
            }

            J3DLightInfo* pInfo = pLight->getLightInfo();
            if (!rState.tex.lightsApplied.insert(pInfo).second) {
                continue;
            }

            rState.tex.lightBackups.push_back({pInfo, pInfo->mLightPosition, pInfo->mLightDirection});

            const Vec pos = pInfo->mLightPosition;
            pInfo->mLightPosition.x = rXform[0][0] * pos.x + rXform[0][1] * pos.y + rXform[0][2] * pos.z + rXform[0][3];
            pInfo->mLightPosition.y = rXform[1][0] * pos.x + rXform[1][1] * pos.y + rXform[1][2] * pos.z + rXform[1][3];
            pInfo->mLightPosition.z = rXform[2][0] * pos.x + rXform[2][1] * pos.y + rXform[2][2] * pos.z + rXform[2][3];

            const Vec dir = pInfo->mLightDirection;
            pInfo->mLightDirection.x = rXform[0][0] * dir.x + rXform[0][1] * dir.y + rXform[0][2] * dir.z;
            pInfo->mLightDirection.y = rXform[1][0] * dir.x + rXform[1][1] * dir.y + rXform[1][2] * dir.z;
            pInfo->mLightDirection.z = rXform[2][0] * dir.x + rXform[2][1] * dir.y + rXform[2][2] * dir.z;
        }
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
        overrideWaterProjection(rState, pModel, index, pWaterMtx->getTexMtxInfo());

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

    bool lerpMaterialTexMtx(State& rState, const void* pOwner, J3DMaterial* pMaterial, bool skipFirst, bool skipSecond) {
        bool changed = false;
        const u32 texGenNum = pMaterial->getTexGenNum();
        for (u32 j = skipFirst ? 1 : 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx == nullptr || (skipSecond && j == 1)) {
                continue;
            }

            float* pLive = &pTexMtx->getMtx()[0][0];
            float scratch[12];
            const bool periodic = pTexMtx->getTexMtxInfo().mProjection == GX_MTX2x4;
            if (resolveTexMtxKeyed(ownerKey(pOwner, pLive), pLive, scratch, false, periodic) == pLive) {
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
        if (J3DColorBlock* pBlock = pMaterial->getColorBlock()) {
            rSnap.lightsCaptured = true;
            for (u32 j = 0; j < 2; j++) {
                if (J3DGXColor* pColor = pBlock->getAmbColor(j)) {
                    rSnap.ambPresent[j] = true;
                    rSnap.amb[j][0] = pColor->r;
                    rSnap.amb[j][1] = pColor->g;
                    rSnap.amb[j][2] = pColor->b;
                    rSnap.amb[j][3] = pColor->a;
                }
            }
            for (u32 j = 0; j < 8; j++) {
                rSnap.lights[j] = pBlock->getLight(j);
                if (rSnap.lights[j] != nullptr) {
                    rSnap.lightInfo[j] = *rSnap.lights[j]->getLightInfo();
                }
            }
        }
        const u32 texGenNum = std::min<u32>(pMaterial->getTexGenNum(), 8);
        for (u32 j = 0; j < texGenNum; j++) {
            if (J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j)) {
                rSnap.texMtxPresent[j] = true;
                std::memcpy(rSnap.texMtx[j], &pTexMtx->getMtx()[0][0], sizeof(rSnap.texMtx[j]));
            }
        }
    }
}

namespace {

void loadSnapshotLights(State& rState, J3DMaterial* pMaterial, const MaterialSnapshot& rSnap) {
    J3DColorBlock* pBlock = pMaterial->getColorBlock();
    if (pBlock == nullptr || !rSnap.lightsCaptured) {
        return;
    }

    for (u32 j = 0; j < 2; j++) {
        J3DGXColor* pColor = pBlock->getAmbColor(j);
        if (pColor == nullptr || !rSnap.ambPresent[j]) {
            continue;
        }

        ColorBackup backup;
        backup.pColor = pColor;
        backup.wide = false;
        backup.value[0] = pColor->r;
        backup.value[1] = pColor->g;
        backup.value[2] = pColor->b;
        backup.value[3] = pColor->a;
        rState.tex.colorBackups.push_back(backup);
        pColor->r = rSnap.amb[j][0];
        pColor->g = rSnap.amb[j][1];
        pColor->b = rSnap.amb[j][2];
        pColor->a = rSnap.amb[j][3];
    }

    for (u32 j = 0; j < 8; j++) {
        J3DLightObj* pLive = pBlock->getLight(j);
        J3DLightObj* pSnap = rSnap.lights[j];
        if (pLive != pSnap) {
            rState.tex.lightSlotBackups.push_back({pBlock, j, pLive});
            pBlock->setLight(j, pSnap);
        }
        if (pSnap == nullptr) {
            continue;
        }

        J3DLightInfo* pInfo = pSnap->getLightInfo();
        bool saved = false;
        for (const LightInfoBackup& rBackup : rState.tex.lightInfoBackups) {
            if (rBackup.pInfo == pInfo) {
                saved = true;
                break;
            }
        }
        if (!saved) {
            rState.tex.lightInfoBackups.push_back({pInfo, *pInfo});
            *pInfo = rSnap.lightInfo[j];
        }
    }
}

void loadSnapshot(State& rState, J3DModel* pModel, const std::vector<MaterialSnapshot>& rSnapshot) {
    J3DModelData* pData = pModel->mModelData;
    if (rSnapshot.size() != pData->getMaterialNum()) {
        return;
    }

    for (u16 i = 0; i < pData->getMaterialNum(); i++) {
        J3DMaterial* pMaterial = pData->getMaterialNodePointer(i);
        const MaterialSnapshot& rSnap = rSnapshot[i];
        loadSnapshotLights(rState, pMaterial, rSnap);
        const u32 texGenNum = std::min<u32>(pMaterial->getTexGenNum(), 8);
        for (u32 j = 0; j < texGenNum; j++) {
            J3DTexMtx* pTexMtx = pMaterial->getTexMtx(j);
            if (pTexMtx != nullptr && rSnap.texMtxPresent[j]) {
                backupTexMtx(rState, pTexMtx);
                std::memcpy(&pTexMtx->getMtx()[0][0], rSnap.texMtx[j], sizeof(rSnap.texMtx[j]));
            }
        }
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

void applyInterpolatedTexMtx(State& rState, J3DModel* pModel, const std::vector<MaterialSnapshot>& rSnapshot, camera_process_class* pCamera, bool mainView) {
    loadSnapshot(rState, pModel, rSnapshot);

    Mtx lightXform;
    const bool relight = mainView && rState.camera.applied && std::memcmp(rState.camera.backup.viewMtx, pCamera->view.viewMtx, sizeof(Mtx)) != 0;
    if (relight) {
        Mtx tickInv;
        cMtx_inverse(rState.camera.backup.viewMtx, tickInv);
        cMtx_concat(pCamera->view.viewMtx, tickInv, lightXform);
    }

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
        if (lerpMaterialTexMtx(rState, pModel, pMaterial, water, cloudShadow)) {
            materialChanged = true;
        }
        if (lerpMaterialColors(rState, pModel, pMaterial)) {
            materialChanged = true;
        }
        if (relight) {
            relightMaterial(rState, pMaterial, lightXform);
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
            if (pPacket == nullptr) {
                continue;
            }
            if (pPacket->getDisplayListObj() != nullptr) {
                backupDisplayList(rState, pPacket->getDisplayListObj());
            }
            J3DShapePacket* pInitShapePacket = pPacket->mpInitShapePacket;
            if (pInitShapePacket != nullptr && pInitShapePacket->getDisplayListObj() != nullptr) {
                backupDisplayList(rState, pInitShapePacket->getDisplayListObj());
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
        it->pInfo->mLightDirection = it->direction;
    }
    rState.tex.lightBackups.clear();
    rState.tex.lightsApplied.clear();

    for (auto it = rState.tex.lightInfoBackups.rbegin(); it != rState.tex.lightInfoBackups.rend(); ++it) {
        *it->pInfo = it->info;
    }
    rState.tex.lightInfoBackups.clear();

    for (auto it = rState.tex.lightSlotBackups.rbegin(); it != rState.tex.lightSlotBackups.rend(); ++it) {
        it->pBlock->setLight(it->slot, it->pLight);
    }
    rState.tex.lightSlotBackups.clear();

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

const float* resolveTexMtx(const float* pMtx, float* pScratch, bool strict) {
    return resolveTexMtxKeyed(pMtx, pMtx, pScratch, strict, true);
}

static bool isAffineTexMtx(const float* pMtx) {
    return std::fabs(pMtx[8]) < 1e-5f && std::fabs(pMtx[9]) < 1e-5f && std::fabs(pMtx[10] - 1.0f) < 1e-5f && std::fabs(pMtx[11]) < 1e-5f;
}

const float* detail::resolveTexMtxKeyed(const void* pKey, const float* pMtx, float* pScratch, bool strict, bool periodic) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return pMtx;
    }

    const uint32_t tick = rState.tick;

    MtxEntry& rEntry = rState.matrix.tracked[pKey];
    const bool steady = advance(rEntry, pMtx, tick);
    if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
        return pMtx;
    }

    float delta[12];
    for (int i = 0; i < 12; i++) {
        delta[i] = rEntry.cur[i] - rEntry.prev[i];
    }

    const bool wrap = periodic || (isAffineTexMtx(rEntry.prev) && isAffineTexMtx(rEntry.cur));
    const float transJump = kTexMtxJumpDist * (1.0f + std::fabs(rEntry.cur[11]));
    for (int i = 0; i < 12; i++) {
        if (i == 3 || i == 7) {
            if (wrap) {
                delta[i] -= std::round(delta[i]);
            } else if (std::fabs(delta[i]) > transJump) {
                return pMtx;
            }
        } else if (std::fabs(delta[i]) > kTexMtxJumpDist * 8.0f) {
            return pMtx;
        }
        if (strict && std::fabs(delta[i]) > kPaneTexMtxJumpDist) {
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
