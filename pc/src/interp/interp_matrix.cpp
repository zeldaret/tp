#include "interp_internal.hpp"

namespace cr::interp {

using namespace detail;

namespace detail {

const float* resolveTracked(State& rState, const void* pKey, const float* pData, float jumpDist, float distScale, float* pScratch) {
    const uint32_t tick = rState.tick;

    MtxEntry& rEntry = rState.matrix.tracked[pKey];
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

const void* worldKey(const void* pBase, unsigned index) {
    return reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(pBase) * 1469598103ull + index * 2 + 1);
}

}  // namespace detail

void loadPosMtxImm(const float mtx[3][4], unsigned int id) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || rState.matrix.suppressed || mtx == reinterpret_cast<const float(*)[4]>(j3dSys.mViewMtx)) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    float out[12];
    const float* pMtx = resolveTracked(rState, mtx, &mtx[0][0], kMtxJumpDist, 0.6f, out);
    GXLoadPosMtxImm(pMtx == out ? reinterpret_cast<const float(*)[4]>(out) : mtx, id);
}

void loadShadowMtx(const float mtx[3][4], unsigned int id) {
    State& rState = state();
    camera_process_class* pCamera = findCamera();
    if (!rState.enabled.load(std::memory_order_relaxed) || pCamera == nullptr) {
        GXLoadPosMtxImm(mtx, id);
        return;
    }

    const int slot = id == GX_PNMTX0 ? 0 : 1;
    ShadowFrame& rCur = rState.matrix.shadowCur[slot];
    ShadowFrame& rPrev = rState.matrix.shadowPrev[slot];
    if (rCur.tick != rState.tick) {
        rPrev = std::move(rCur);
        rCur = ShadowFrame();
        rCur.tick = rState.tick;
        rPrev.claimed.assign(rPrev.entries.size(), false);
    }

    Mtx tickView;
    std::memcpy(tickView, rState.camera.applied ? rState.camera.backup.viewMtx : pCamera->view.viewMtx, sizeof(Mtx));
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

bool resolveShadowLight(const void* pKey, const void* pPrevKey, const float* pCur, float* pOut) {
    State& rState = state();
    if (!rState.drawing) {
        return false;
    }

    auto found = rState.fx.shadowLights.find(pKey);
    if (found == rState.fx.shadowLights.end()) {
        Tracked<3> entry;
        auto prevFound = rState.fx.shadowLights.find(pPrevKey);
        if (prevFound != rState.fx.shadowLights.end()) {
            entry = prevFound->second;
            rState.fx.shadowLights.erase(prevFound);
        }
        found = rState.fx.shadowLights.emplace(pKey, entry).first;
    }

    Tracked<3>& rLight = found->second;
    advance(rLight, pCur, rState.tick);
    if (!rState.inDraw || !rLight.hasPrev) {
        return false;
    }

    const float prevLen = std::sqrt(dot3(rLight.prev, rLight.prev));
    const float curLen = std::sqrt(dot3(rLight.cur, rLight.cur));
    if (prevLen < 1e-4f || curLen < 1e-4f) {
        return false;
    }

    float dir[3];
    for (int i = 0; i < 3; i++) {
        const float prevDir = rLight.prev[i] / prevLen;
        const float curDir = rLight.cur[i] / curLen;
        dir[i] = prevDir + (curDir - prevDir) * rState.drawAlpha;
    }

    const float dirLen = std::sqrt(dot3(dir, dir));
    const float dirDot = (rLight.prev[0] * rLight.cur[0] + rLight.prev[1] * rLight.cur[1] + rLight.prev[2] * rLight.cur[2]) / (prevLen * curLen);
    if (dirLen < 1e-4f || dirDot < kShadowLightMinDot) {
        return false;
    }

    const float len = prevLen + (curLen - prevLen) * rState.drawAlpha;
    for (int i = 0; i < 3; i++) {
        pOut[i] = dir[i] / dirLen * len;
    }
    return true;
}

void loadResolvedMtx(const float mtx[3][4], unsigned int id) {
    Mtx world;
    std::memcpy(world, mtx, sizeof(world));
    Mtx view;
    cMtx_concat(j3dSys.mViewMtx, world, view);
    GXLoadPosMtxImm(view, id);
    GXLoadNrmMtxImm(view, id);
}

void loadWorldMtx(const void* pBase, unsigned index, const float mtx[3][4], unsigned int id) {
    State& rState = state();
    const float* pWorld = &mtx[0][0];
    float out[12];
    if (rState.enabled.load(std::memory_order_relaxed)) {
        pWorld = resolveTracked(rState, worldKey(pBase, index), pWorld, kMtxJumpDist, 0.0f, out);
    }

    loadResolvedMtx(reinterpret_cast<const float(*)[4]>(pWorld), id);
}

void resolveWorldPos(const void* pBase, unsigned index, const float* pCur, float* pOut) {
    State& rState = state();
    const float cur[12] = {1.0f, 0.0f, 0.0f, pCur[0], 0.0f, 1.0f, 0.0f, pCur[1], 0.0f, 0.0f, 1.0f, pCur[2]};
    const float* pWorld = cur;
    float out[12];
    if (rState.enabled.load(std::memory_order_relaxed)) {
        pWorld = resolveTracked(rState, worldKey(pBase, index), cur, kWorldPosJumpDist, 0.0f, out);
    }

    pOut[0] = pWorld[3];
    pOut[1] = pWorld[7];
    pOut[2] = pWorld[11];
}

void setMatrixInterpSuppressed(bool suppressed) {
    state().matrix.suppressed = suppressed;
}

}  // namespace cr::interp

extern "C" void cr_GXLoadPosMtxImm(const f32 mtx[3][4], u32 id) {
    cr::interp::loadPosMtxImm(mtx, id);
}
