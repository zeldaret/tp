#ifndef _delta_time_h_
#define _delta_time_h_

#if PLATFORM_PC && defined(__cplusplus)
#include "cr/core/frames/vdt.hpp"
#include "cr/interp/interp.hpp"
#elif !defined(DELTA_TIME)
#define DELTA_TIME 1.0f
#endif

#ifdef __cplusplus
inline float countDown(float timer) {
    return timer > DELTA_TIME ? timer - DELTA_TIME : 0.0f;
}

inline float drawDelta() {
#if PLATFORM_PC
    return DELTA_TIME * cr::interp::ticksThisDraw();
#else
    return DELTA_TIME;
#endif
}

inline bool reachedThisTick(float timer, float mark, float step = DELTA_TIME) {
    return timer <= mark && timer + step > mark;
}

inline bool passedThisTick(float counter, float mark, float step = DELTA_TIME) {
    return counter >= mark && counter - step < mark;
}

inline float stepRatio(float elapsed, float duration) {
    float ratio = (elapsed + DELTA_TIME) / duration;
    return ratio < 1.0f ? ratio : 1.0f;
}

inline bool crossedEvery(float counter, float interval, float step = DELTA_TIME) {
    return floorf(counter / interval) != floorf((counter - step) / interval);
}

inline int retailSteps(float &accum, float amount = DELTA_TIME) {
    accum += amount;
    int steps = 0;
    while (accum >= 1.0f) {
        accum -= 1.0f;
        steps++;
    }
    return steps;
}

inline bool tickDown(float &timer) {
    if (timer <= 0.0f) {
        return false;
    }
    timer = countDown(timer);
    return timer == 0.0f;
}

inline float dtEase(float k) {
    if (DELTA_TIME == 1.0f) {
        return k;
    }
    if (k >= 1.0f) {
        return 1.0f;
    }
    if (k <= 0.0f) {
        return 0.0f;
    }
    return 1.0f - powf(1.0f - k, DELTA_TIME);
}

inline float tickChance(float chance) {
    return dtEase(chance);
}

inline float dtDecay(float k) {
    if (DELTA_TIME == 1.0f) {
        return k;
    }
    return powf(k, DELTA_TIME);
}

inline float dampedForceScale(float rate) {
    if (rate == 1.0f) {
        return DELTA_TIME * DELTA_TIME;
    }
    return DELTA_TIME * (1.0f - powf(rate, DELTA_TIME)) / (1.0f - rate);
}

inline float wrapAngle(float angle) {
    if (angle >= 32768.0f) {
        angle -= 65536.0f;
    } else if (angle < -32768.0f) {
        angle += 65536.0f;
    }
    return angle;
}
#endif

#endif
