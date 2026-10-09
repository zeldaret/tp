#include "cr/core/frames/vdt.hpp"

#if !defined(__SWITCH__)
#include <SDL3/SDL_timer.h>
#endif
#include <rainfall/platform/pc.h>
#include <rainfall/platform.h>
#include "d/d_com_inf_game.h"

namespace {
u64 lastCounter = 0;
int initialized = 0;
int wasStale = 0;
float lastUnit = 0.0f;
float virtualTickAccum = 0.0f;
float forcedDelta = 0.0f;

float deltaTime = 1.0f;
int virtual30FpsTick = 1;
float targetFrameTime = 1.0f / 30.0f;
float targetFramerate = 60.0f;
float selectedFramerate = 60.0f;
float curFps = 0.0f;
float override = 1.0f;

int frameSkip = 1;
int scaleTime = 1;
int ticksElapsed = 0;
int menuTicksElapsed = 0;
float timeElapsed = 0.0f;
float menuTimeElapsed = 0.0f;
float frameCounter = 0.0f;
float timeError = 0.0f;

int shouldUpdateGameLogic = 1;
int staleMode = 0;
float simulationDelta = 0.0f;
constexpr float MAX_DT_FPS = 120.0f;
} // namespace

namespace cr::vdt {

void setStaleMode(int mode) {
    staleMode = mode;
}

int getStaleMode() {
    return staleMode;
}

int doUpdateLogic() {
    return shouldUpdateGameLogic;
}

void setTargetFPS(float fps) {
    if (fps <= 0.0f) {
        targetFramerate = 0.0f;
        targetFrameTime = 0.0f;
        return;
    }

    if (fps < 1.0f) {
        fps = 1.0f;
    }

    targetFramerate = fps;
    targetFrameTime = 1.0f / fps;
}

float getTargetFPS() {
    return targetFramerate;
}

void setSelectedFramerate(float fps) {
    selectedFramerate = fps;
    setTargetFPS(fps);
}

float getSelFramerate() {
    return selectedFramerate;
}

void setForcedVDT(float dt) {
    if (dt <= 0.0f) {
        forcedDelta = 0.0f;
        return;
    }

    if (dt < 1.0f / 64.0f) {
        dt = 1.0f / 64.0f;
    }

    if (dt > 4.0f) {
        dt = 4.0f;
    }

    forcedDelta = dt;
}

float getForcedVDT() {
    return forcedDelta;
}

bool isForcedVDT() {
    return forcedDelta > 0.0f;
}

void resetVirtualTickAccum() {
    virtualTickAccum = 0.0f;
    frameCounter = 0.0f;
}

float fps() {
    return curFps;
}

void setFPS(float value) {
    curFps = value;
}

void update() {
    static const u64 counterFreq = rfPlatformGetPerformanceFrequency();
    const u64 currentCounter = rfPlatformGetPerformanceCounter();

    float targetFps = targetFramerate;
    const bool hasLimit = targetFps > 0.0f && targetFps < 9000.0f;

    if (!hasLimit) {
        targetFps = 60.0f;
    }

    const float unit = 30.0f / targetFps;

    if (!initialized) {
        lastCounter = currentCounter;
        initialized = 1;
        deltaTime = unit;
        return;
    }

    if (forcedDelta > 0.0f) {
        lastCounter = currentCounter;
        lastUnit = -1.0f;
        wasStale = staleMode;

        deltaTime = staleMode ? 0.0f : forcedDelta;
    } else {
        const u64 deltaCounter = currentCounter - lastCounter;
        lastCounter = currentCounter;

        float measured = counterFreq > 0
            ? (static_cast<float>(deltaCounter) /
               static_cast<float>(counterFreq)) * 30.0f
            : unit;

        if (wasStale != 0 || lastUnit != unit) {
            measured = unit;
        }

        wasStale = staleMode;
        lastUnit = unit;

        const float maxStep = unit > 1.0f
            ? (unit < 4.0f ? unit : 4.0f)
            : 1.0f;

        if (measured > maxStep) {
            measured = maxStep;
        }

        // TODO: rate snapping
        if (!hasLimit) {
            deltaTime = measured;
        } else if (unit >= 1.0f - 0.001f) {
            deltaTime = 1.0f;
        } else {
            deltaTime = unit;
        }

        if (staleMode) {
            deltaTime = 0.0f;
        } else if (override > 0.0f && override != 1.0f) {
            deltaTime *= override;
        }
    }

    if (staleMode) {
        virtual30FpsTick = 0;
    } else {
        virtualTickAccum += deltaTime;

        int ticks = 0;
        while (virtualTickAccum >= 1.0f) {
            virtualTickAccum -= 1.0f;
            ++ticks;

            if (ticks >= 4) {
                break;
            }
        }

        virtual30FpsTick = ticks;
    }
}

float get() {
    return simulationDelta > 0.0f ? simulationDelta : deltaTime;
}

void setSimulationDelta(float simulationFPS) {
    simulationFPS = snapSimulationFPS(simulationFPS);
    simulationDelta = 30.0f / simulationFPS;
}

float snapSimulationFPS(float fps) {
    if (fps <= 0.0f) {
        fps = MAX_DT_FPS;
    }

    fps = std::floor(fps / 30.0f) * 30.0f;

    if (fps < 30.0f) {
        fps = 30.0f;
    }

    if (fps > MAX_DT_FPS) {
        fps = MAX_DT_FPS;
    }

    return fps;
}

void clearSimulationDelta() {
    simulationDelta = 0.0f;
}

} // namespace cr::vdt
