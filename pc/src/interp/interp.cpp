#include "interp_internal.hpp"

#include "cr/freecam/freecam.hpp"

namespace cr::interp::detail {

State& state() {
    static State sState;
    return sState;
}

}  // namespace cr::interp::detail

namespace cr::interp {

using namespace detail;

namespace {

    void applyPendingEnable(State& rState) {
        const bool wanted = rState.wanted.load();
        if (rState.enabled.load() == wanted) {
            return;
        }

        rState.model.entries.clear();
        rState.matrix.tracked.clear();
        rState.pane.local.clear();
        rState.pane.snaps.clear();
        rState.pane.anm.clear();
        rState.drawState.snaps.clear();
        rState.pane.sequenced.clear();
        rState.pane.explicitFrames.clear();
        rState.tex.srts.clear();
        rState.model.viewed.clear();
        rState.model.posed.clear();
        rState.model.deformed.clear();
        rState.tex.dlBackups.clear();
        rState.tex.backups.clear();
        rState.tex.texMtxSaved.clear();
        rState.tex.infoBackups.clear();
        rState.matrix.shadowCur[0] = rState.matrix.shadowCur[1] = ShadowFrame();
        rState.matrix.shadowPrev[0] = rState.matrix.shadowPrev[1] = ShadowFrame();
        rState.fx.shifted.clear();
        rState.fx.shadowLights.clear();
        rState.camera.track = CameraState();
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

unsigned ticksThisDraw() {
    return state().drawTicks;
}

float drawAlpha() {
    State& rState = state();
    return rState.enabled.load(std::memory_order_relaxed) ? rState.drawAlpha : 1.0f;
}

// W dusklight for the refrence
void requestSync(unsigned ticks) {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed) || ticks == 0) {
        return;
    }

    rState.syncLastTick = std::max(rState.syncLastTick, rState.tick + ticks - 1);
}

void beginTick() {
    State& rState = state();
    rState.pendingTicks++;
    applyPendingEnable(rState);
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    rState.tick++;
    rState.model.viewed.clear();
}

void endTick() {
    State& rState = state();
    if (!rState.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    const uint32_t tick = rState.tick;

    pruneModels(rState);
    pruneStale(rState.matrix.tracked, tick);
    pruneStale(rState.pane.local, tick);
    pruneStale(rState.pane.sequenced, tick);
    pruneStale(rState.pane.anm, tick);
    pruneStale(rState.drawState.snaps, tick);
    pruneStale(rState.pane.explicitFrames, tick);
    pruneStale(rState.tex.srts, tick);
    pruneStale(rState.tex.colors, tick);
    pruneStale(rState.fx.particles, tick);
    pruneStale(rState.fx.emitters, tick);
    pruneStale(rState.fx.shadowLights, tick);
    pruneStale(rState.fx.emitterRots, tick);
    captureCameraTick(rState);
    captureTrimTick(rState);
}

void beginDraw(float alpha, bool ticked) {
    State& rState = state();
    rState.fx.scratch.clear();
    applyPendingEnable(rState);
    const CameraState& rCamera = rState.camera.track;
    const bool cameraCut = rCamera.cut && rCamera.curTick == rState.tick;
    rState.drawAlpha = (rState.syncLastTick >= rState.tick || cameraCut) ? 1.0f : alpha;
    rState.replay = !ticked;
    rState.drawTicks = rState.pendingTicks;
    rState.pendingTicks = 0;
    rState.drawing = rState.enabled.load(std::memory_order_relaxed);
    rState.pane.calls.clear();
    rState.pane.localCalls.clear();
    rState.pane.anmCalls.clear();
    rState.drawState.calls.clear();
    rState.pane.pendingKey = 0;
    std::memset(rState.pane.sequenceCalls, 0, sizeof(rState.pane.sequenceCalls));

    if (!rState.enabled.load(std::memory_order_relaxed) || (rState.drawAlpha >= 1.0f && !cr::freecam::active())) {
        return;
    }

    rState.inDraw = true;
    beginTrimDraw(rState, alpha);
    const bool cameraInterp = beginCameraDraw(rState, alpha);
    applyModelsForDraw(rState, cameraInterp, alpha);
}

void endDraw() {
    State& rState = state();
    rState.replay = false;
    rState.drawing = false;
    if (!rState.inDraw) {
        return;
    }

    restoreModels(rState);
    restoreTexMtx(rState);
    endCameraDraw(rState);
    endTrimDraw(rState);
    rState.inDraw = false;
}

}  // namespace cr::interp
