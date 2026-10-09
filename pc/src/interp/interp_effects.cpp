#include "interp_internal.hpp"

namespace cr::interp {

using namespace detail;

void* frameScratch(unsigned bytes) {
    State& rState = state();
    rState.fx.scratch.emplace_back(bytes);
    return rState.fx.scratch.back().data();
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

            rState.fx.shifted.emplace_back(pParticle, pParticle->mPosition);
            pParticle->mPosition.x -= pParticle->mVelocity.x * rScale.x * back;
            pParticle->mPosition.y -= pParticle->mVelocity.y * rScale.y * back;
            pParticle->mPosition.z -= pParticle->mVelocity.z * rScale.z * back;
        }
    }
}

void endEmitterDraw() {
    State& rState = state();
    for (auto& rPair : rState.fx.shifted) {
        rPair.first->mPosition = rPair.second;
    }
    rState.fx.shifted.clear();
}

}  // namespace cr::interp
