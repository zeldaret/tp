#include "cr/core/frames/vdt.hpp"

#include "cr/core/frames/frame_pacer.hpp"

#include <algorithm>
#include <iterator>

namespace {

constexpr float MIN_FORCED_DT = 1.0f / 64.0f;
constexpr float MAX_FORCED_DT = 4.0f;
constexpr float FPS_SMOOTHING = 0.1f;
constexpr float AVG_SMOOTHING = 0.05f;
constexpr double FIT_TOLERANCE = 1.05;
constexpr double LOWER_THRESHOLD = 1.15;
constexpr double RAISE_THRESHOLD = 0.6;
constexpr uint64_t LOWER_AFTER_NS = 500000000ULL;
constexpr uint64_t RAISE_AFTER_NS = 3000000000ULL;
constexpr uint64_t COOLDOWN_NS = 2000000000ULL;
constexpr uint64_t SAMPLE_CAP_NS = 100000000ULL;

constexpr int LADDER[] = {30, 32, 40, 48, 60, 64, 80, 96, 120};
constexpr int LADDER_SIZE = static_cast<int>(std::size(LADDER));

int requested = LADDER[0];
int effective = LADDER[0];
int pending = LADDER[0];
int staleMode = 0;
bool paused = false;
bool dtEnabled = true;
bool adaptive = true;
float forcedDelta = 0.0f;
bool forced = false;
float curFps = 0.0f;
double avgFrameNs = 0.0;
double avgWorkNs = 0.0;
uint64_t overloadNs = 0;
uint64_t headroomNs = 0;
uint64_t cooldownNs = 0;

double stepFor(int rate) {
    return static_cast<double>(cr::core::SIM_FRAME_NS) * 30.0 / static_cast<double>(rate);
}

int ladderIndex(int rate) {
    int index = 0;
    for (int i = 0; i < LADDER_SIZE; i++) {
        if (LADDER[i] <= rate) {
            index = i;
        }
    }
    return index;
}

void resetAdaptation() {
    avgFrameNs = 0.0;
    avgWorkNs = 0.0;
    overloadNs = 0;
    headroomNs = 0;
    cooldownNs = COOLDOWN_NS;
}

}  // namespace

namespace cr::vdt {

bool exceedsNativeRate(int fps) {
    return fps <= 0 || fps > LADDER[0];
}

int simRateForFPS(float fps) {
    if (fps <= 0.0f) {
        return LADDER[LADDER_SIZE - 1];
    }
    return LADDER[ladderIndex(static_cast<int>(fps))];
}

void setSimRate(int rate) {
    requested = LADDER[ladderIndex(rate)];
    effective = requested;
    pending = requested;
    resetAdaptation();
}

void requestSimRate(int rate) {
    requested = LADDER[ladderIndex(rate)];
    pending = requested;
    resetAdaptation();
}

void setEnabled(bool enabled) {
    dtEnabled = enabled;
    resetAdaptation();
}

bool isEnabled() {
    return dtEnabled;
}

void setAdaptive(bool value) {
    adaptive = value;
}

int getSimRate() {
    return dtEnabled ? effective : LADDER[0];
}

void commit() {
    effective = pending;
}

int getRequestedRate() {
    return requested;
}

void setStaleMode(int mode) {
    staleMode = mode;
}

int getStaleMode() {
    return staleMode;
}

void setPaused(bool value) {
    if (paused == value) {
        return;
    }
    paused = value;
    resetAdaptation();
}

bool isPaused() {
    return paused;
}

void setForcedVDT(float dt) {
    forced = true;
    forcedDelta = dt <= 0.0f ? 0.0f : std::clamp(dt, MIN_FORCED_DT, MAX_FORCED_DT);
}

void clearForcedVDT() {
    forced = false;
    forcedDelta = 0.0f;
}

float getForcedVDT() {
    return forcedDelta;
}

bool isForcedVDT() {
    return forced;
}

float fps() {
    return curFps;
}

void setFPS(float value) {
    curFps = value;
}

void reportFrame(uint64_t frameNs, uint64_t workNs) {
    if (frameNs == 0) {
        return;
    }

    frameNs = std::min(frameNs, SAMPLE_CAP_NS);
    workNs = std::min(workNs, SAMPLE_CAP_NS);

    const float instant = 1.0e9f / static_cast<float>(frameNs);
    curFps = curFps <= 0.0f ? instant : curFps + (instant - curFps) * FPS_SMOOTHING;

    avgFrameNs = avgFrameNs <= 0.0 ? static_cast<double>(frameNs) : avgFrameNs + (frameNs - avgFrameNs) * AVG_SMOOTHING;
    avgWorkNs = avgWorkNs <= 0.0 ? static_cast<double>(workNs) : avgWorkNs + (workNs - avgWorkNs) * AVG_SMOOTHING;

    if (staleMode || paused || !dtEnabled || !adaptive) {
        return;
    }

    cooldownNs = cooldownNs > frameNs ? cooldownNs - frameNs : 0;
    if (cooldownNs > 0) {
        return;
    }

    if (effective > LADDER[0] && avgFrameNs > stepFor(effective) * LOWER_THRESHOLD) {
        headroomNs = 0;
        overloadNs += frameNs;
        if (overloadNs >= LOWER_AFTER_NS) {
            const int fit = ladderIndex(static_cast<int>(1.0e9 / avgFrameNs * FIT_TOLERANCE));
            pending = LADDER[std::min(fit, ladderIndex(effective) - 1)];
            resetAdaptation();
        }
        return;
    }
    overloadNs = 0;

    const int nextRate = LADDER[std::min(ladderIndex(effective) + 1, LADDER_SIZE - 1)];
    if (effective < requested && avgWorkNs < stepFor(nextRate) * RAISE_THRESHOLD) {
        headroomNs += frameNs;
        if (headroomNs >= RAISE_AFTER_NS) {
            pending = nextRate;
            resetAdaptation();
        }
    } else {
        headroomNs = 0;
    }
}

float get() {
    if (staleMode || paused) {
        return 0.0f;
    }
    if (forced) {
        return forcedDelta;
    }
    return 30.0f / static_cast<float>(getSimRate());
}

uint64_t getStepNs() {
    return static_cast<uint64_t>(stepFor(getSimRate()));
}

}  // namespace cr::vdt
