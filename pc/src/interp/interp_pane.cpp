#include "interp_internal.hpp"

#include <JSystem/J2DGraph/J2DPane.h>

namespace cr::interp {

using namespace detail;

namespace {

    const float* resolvePaneKeyed(State& rState, const void* pPane, uint64_t key, const float* pLocal, float* pScratch) {
        const uint32_t tick = rState.tick;

        PaneEntry& rEntry = rState.pane.local[key];
        const bool steady = advance(rEntry, pLocal, tick);
        if (!rState.inDraw || !steady || std::memcmp(rEntry.prev, rEntry.cur, sizeof(rEntry.cur)) == 0) {
            return pLocal;
        }

        Xform prev, cur;
        decompose(rEntry.prev, prev);
        decompose(rEntry.cur, cur);
        const bool scoped = rState.pane.scope != 0;
        if (std::sqrt(translationDistSq(prev, cur)) > (scoped ? kKeyedJumpDist : kPaneJumpDist)) {
            return pLocal;
        }

        auto found = scoped ? rState.pane.snaps.end() : rState.pane.snaps.find(pPane);
        auto policy = scoped ? rState.pane.policies.end() : rState.pane.policies.find(pPane);
        const bool tickJump = found != rState.pane.snaps.end() && found->second.jumpTick == tick;
        const bool policyJump = policy != rState.pane.policies.end() && policy->second.hasJump;
        if (tickJump || policyJump) {
            const float jumpTrans = tickJump ? found->second.jumpTrans : policy->second.jumpTrans;
            const float jumpScale = tickJump ? found->second.jumpScale : policy->second.jumpScale;
            if (std::sqrt(translationDistSq(prev, cur)) > jumpTrans) {
                return pLocal;
            }
            for (int col = 0; col < 2; col++) {
                const float prevLen = std::sqrt(rEntry.prev[col] * rEntry.prev[col] + rEntry.prev[4 + col] * rEntry.prev[4 + col]);
                const float curLen = std::sqrt(rEntry.cur[col] * rEntry.cur[col] + rEntry.cur[4 + col] * rEntry.cur[4 + col]);
                if (std::fabs(curLen - prevLen) > jumpScale * std::max(prevLen, curLen)) {
                    return pLocal;
                }
            }
        }

        lerpXform(prev, cur, rState.drawAlpha, pScratch);

        const bool tickLock = found != rState.pane.snaps.end() && found->second.lockTick == tick;
        const bool policyLock = policy != rState.pane.policies.end() && policy->second.lockPosition;
        if (tickLock || policyLock) {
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

    const auto skip = rState.pane.snaps.find(pPane);
    if (skip != rState.pane.snaps.end() && skip->second.skipTick == rState.tick) {
        return pLocal;
    }

    uint64_t index = 0;
    const uint64_t scopeMix = static_cast<uint64_t>(rState.pane.scope) * 0x9E3779B97F4A7C15ull;
    if (rState.pane.scope == 0 && rState.drawing) {
        uint8_t& rCalls = rState.pane.localCalls[pPane];
        index = rCalls < 255 ? rCalls++ : 255;
    }

    return resolvePaneKeyed(rState, pPane, ((static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pPane)) << 8) | index) ^ scopeMix, pLocal, pScratch);
}

void beginExplicitDims(float width, float height) {
    State& rState = state();
    rState.pane.pendingDims[0] = width;
    rState.pane.pendingDims[1] = height;
    rState.pane.pendingDimsValid = true;
}

void endExplicitDims(float* pWidth, float* pHeight) {
    State& rState = state();
    if (rState.pane.outDimsValid) {
        *pWidth = rState.pane.outDims[0];
        *pHeight = rState.pane.outDims[1];
    }
    rState.pane.outDimsValid = false;
}

const float* resolvePaneExplicit(const void* pPane, const float* pLocal, float* pScratch) {
    State& rState = state();
    const bool hasDims = rState.pane.pendingDimsValid;
    const float dims[2] = {rState.pane.pendingDims[0], rState.pane.pendingDims[1]};
    const uint32_t key = rState.pane.pendingKey != 0 ? rState.pane.pendingKey : rState.pane.scope;
    rState.pane.pendingKey = 0;
    rState.pane.pendingDimsValid = false;
    rState.pane.outDimsValid = false;
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.drawing) {
        return pLocal;
    }

    const uint32_t tick = rState.tick;

    uint8_t& rCalls = rState.pane.calls[pPane];
    const size_t callIndex = rCalls < 255 ? rCalls++ : 255;

    ExplicitFrame& rFrame = rState.pane.explicitFrames[pPane];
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
            rState.pane.outDims[i] = rEntry.prevDims[i] + (rEntry.dims[i] - rEntry.prevDims[i]) * rState.drawAlpha;
        }
        rState.pane.outDimsValid = true;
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

    uint8_t& rCalls = rState.pane.sequenceCalls[channel];
    const uint64_t index = rCalls < 255 ? rCalls++ : 255;
    Tracked<4>& rEntry = rState.pane.sequenced[(static_cast<uint64_t>(channel + 1) << 56) | index];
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

void setDrawScope(unsigned scope) {
    state().pane.scope = scope + 1;
}

void clearDrawScope() {
    state().pane.scope = 0;
}

void setExplicitKey(unsigned key) {
    state().pane.pendingKey = key + 1;
}

void markPaneJump(const void* pPane, float transThreshold, float scaleRatio) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    PaneSnap& rSnap = rState.pane.snaps[pPane];
    rSnap.jumpTick = rState.tick;
    rSnap.jumpTrans = transThreshold;
    rSnap.jumpScale = scaleRatio;
}

void skipPaneInterp(const void* pPane) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.pane.snaps[pPane].skipTick = rState.tick;
}

void lockPanePosition(const void* pPane) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.pane.snaps[pPane].lockTick = rState.tick;
}

float resolveAnmFrame(const void* pAnm, float frame) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.drawing) {
        return frame;
    }

    uint8_t& rCalls = rState.pane.anmCalls[pAnm];
    const uint64_t index = rCalls < 255 ? rCalls++ : 255;
    Tracked<1>& rEntry = rState.pane.anm[(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pAnm)) << 8) | index];
    const bool steady = advance(rEntry, &frame, rState.tick);
    if (!rState.inDraw || !steady) {
        return frame;
    }

    const float delta = rEntry.cur[0] - rEntry.prev[0];
    if (delta <= 0.0f || delta > kAnmMaxStep) {
        return frame;
    }
    return rEntry.prev[0] + delta * rState.drawAlpha;
}

void setPanePolicy(const void* pPane, float transThreshold, float scaleRatio) {
    PanePolicy& rPolicy = state().pane.policies[pPane];
    rPolicy.hasJump = true;
    rPolicy.jumpTrans = transThreshold;
    rPolicy.jumpScale = scaleRatio;
}

void setPaneTreePolicy(J2DPane* pRoot, float transThreshold, float scaleRatio) {
    if (pRoot == nullptr) {
        return;
    }

    setPanePolicy(pRoot, transThreshold, scaleRatio);
    for (J2DPane* pChild = pRoot->getFirstChildPane(); pChild != nullptr; pChild = pChild->getNextChildPane()) {
        setPaneTreePolicy(pChild, transThreshold, scaleRatio);
    }
}

void setPaneLockPolicy(const void* pPane, bool lock) {
    state().pane.policies[pPane].lockPosition = lock;
}

void forgetPane(const void* pPane) {
    State& rState = state();
    rState.pane.policies.erase(pPane);
    rState.pane.snaps.erase(pPane);
}

void restoreDrawState(void* pObject, unsigned size) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || !rState.drawing || pObject == nullptr || size == 0) {
        return;
    }

    char stackProbe;
    const intptr_t stackDist = reinterpret_cast<intptr_t>(pObject) - reinterpret_cast<intptr_t>(&stackProbe);
    if (stackDist > -(1 << 20) && stackDist < (1 << 20)) {
        return;
    }

    uint8_t& rCalls = rState.drawState.calls[pObject];
    const uint64_t index = rCalls < 255 ? rCalls++ : 255;
    DrawSnapshot& rSnap = rState.drawState.snaps[(static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pObject)) << 8) | index];
    unsigned char* pBytes = static_cast<unsigned char*>(pObject);
    if (!rState.replay) {
        rSnap.bytes.assign(pBytes, pBytes + size);
        rSnap.tick = rState.tick;
        return;
    }

    if (rSnap.tick == rState.tick && rSnap.bytes.size() == size) {
        std::memcpy(pBytes, rSnap.bytes.data(), size);
    }
}

}  // namespace cr::interp
