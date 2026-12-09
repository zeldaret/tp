#include "interp_internal.hpp"

#include "cr/core/frames/vdt.hpp"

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
    const float tickBack = back * cr::vdt::get();
    const JGeometry::TVec3<f32>& rScale = pEmitter->mGlobalScl;

    const float trs[3] = {pEmitter->mGlobalTrs.x, pEmitter->mGlobalTrs.y, pEmitter->mGlobalTrs.z};
    Tracked<3>& rEmitter = rState.fx.emitters[pEmitter];
    advance(rEmitter, trs, rState.tick);

    Tracked<12>& rRot = rState.fx.emitterRots[pEmitter];
    const float* pLiveRot = &pEmitter->mGlobalRot[0][0];
    const bool rotSteady = advance(rRot, pLiveRot, rState.tick);
    if (rotSteady && std::memcmp(rRot.prev, rRot.cur, sizeof(rRot.cur)) != 0) {
        Xform prevRot, curRot;
        decompose(rRot.prev, prevRot);
        decompose(rRot.cur, curRot);
        if (prevRot.rigid && curRot.rigid && std::fabs(quatDot(prevRot.q, curRot.q)) > kEmitterRotMinDot) {
            std::array<float, 12> original;
            std::memcpy(original.data(), pLiveRot, sizeof(float) * 12);
            rState.fx.shiftedRots.emplace_back(pEmitter, original);

            float out[12];
            lerpXform(prevRot, curRot, rState.drawAlpha, out);
            std::memcpy(&pEmitter->mGlobalRot[0][0], out, sizeof(out));
        }
    }

    float emitterShift[3] = {0.0f, 0.0f, 0.0f};
    if (rEmitter.hasPrev) {
        const float dx = rEmitter.cur[0] - rEmitter.prev[0];
        const float dy = rEmitter.cur[1] - rEmitter.prev[1];
        const float dz = rEmitter.cur[2] - rEmitter.prev[2];
        if (dx * dx + dy * dy + dz * dz <= kParticleJumpDist * kParticleJumpDist) {
            emitterShift[0] = dx * back;
            emitterShift[1] = dy * back;
            emitterShift[2] = dz * back;
        }
    }

    JPAList<JPABaseParticle>* lists[2] = {&pEmitter->mAlivePtclBase, &pEmitter->mAlivePtclChld};
    for (JPAList<JPABaseParticle>* pList : lists) {
        for (JPANode<JPABaseParticle>* pNode = pList->getFirst(); pNode != nullptr; pNode = pNode->getNext()) {
            JPABaseParticle* pParticle = pNode->getObject();
            if (pParticle->mAge < 1) {
                if (emitterShift[0] != 0.0f || emitterShift[1] != 0.0f || emitterShift[2] != 0.0f) {
                    rState.fx.shifted.emplace_back(pParticle, pParticle->mPosition);
                    pParticle->mPosition.x -= emitterShift[0];
                    pParticle->mPosition.y -= emitterShift[1];
                    pParticle->mPosition.z -= emitterShift[2];
                }
                continue;
            }

            ParticleTrack& rTrack = rState.fx.particles[pParticle];
            if (rTrack.tick != rState.tick) {
                const int gap = static_cast<int>(rState.tick - rTrack.tick);
                const bool known = rTrack.tick != 0;
                rTrack.frozen = known && rTrack.age == pParticle->mAge;
                rTrack.hasPrev = known && rTrack.age + gap == pParticle->mAge;
                if (rTrack.hasPrev) {
                    const float keep = static_cast<float>(gap - 1) / static_cast<float>(gap);
                    rTrack.prev[0] = rTrack.cur[0] + (pParticle->mPosition.x - rTrack.cur[0]) * keep;
                    rTrack.prev[1] = rTrack.cur[1] + (pParticle->mPosition.y - rTrack.cur[1]) * keep;
                    rTrack.prev[2] = rTrack.cur[2] + (pParticle->mPosition.z - rTrack.cur[2]) * keep;
                }
                rTrack.cur[0] = pParticle->mPosition.x;
                rTrack.cur[1] = pParticle->mPosition.y;
                rTrack.cur[2] = pParticle->mPosition.z;
                rTrack.age = pParticle->mAge;
                rTrack.tick = rState.tick;
            }

            rState.fx.shifted.emplace_back(pParticle, pParticle->mPosition);

            const bool steady = rTrack.hasPrev && 
                                rTrack.cur[0] == pParticle->mPosition.x 
                             && rTrack.cur[1] == pParticle->mPosition.y 
                             && rTrack.cur[2] == pParticle->mPosition.z;

            if (steady) {
                const float dx = rTrack.cur[0] - rTrack.prev[0];
                const float dy = rTrack.cur[1] - rTrack.prev[1];
                const float dz = rTrack.cur[2] - rTrack.prev[2];
                if (dx * dx + dy * dy + dz * dz <= kParticleJumpDist * kParticleJumpDist) {
                    pParticle->mPosition.x = rTrack.prev[0] + dx * rState.drawAlpha;
                    pParticle->mPosition.y = rTrack.prev[1] + dy * rState.drawAlpha;
                    pParticle->mPosition.z = rTrack.prev[2] + dz * rState.drawAlpha;
                }
                continue;
            }

            if (rTrack.frozen) {
                continue;
            }

            pParticle->mPosition.x -= pParticle->mVelocity.x * rScale.x * tickBack;
            pParticle->mPosition.y -= pParticle->mVelocity.y * rScale.y * tickBack;
            pParticle->mPosition.z -= pParticle->mVelocity.z * rScale.z * tickBack;
        }
    }
}

void endEmitterDraw() {
    State& rState = state();
    for (auto& rPair : rState.fx.shifted) {
        rPair.first->mPosition = rPair.second;
    }
    rState.fx.shifted.clear();

    for (auto& rPair : rState.fx.shiftedRots) {
        std::memcpy(&rPair.first->mGlobalRot[0][0], rPair.second.data(), sizeof(float) * 12);
    }
    rState.fx.shiftedRots.clear();
}

}  // namespace cr::interp
