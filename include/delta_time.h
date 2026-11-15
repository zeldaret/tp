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

inline bool reachedThisTick(float timer, float mark) {
    return timer <= mark && timer + DELTA_TIME > mark;
}

inline bool passedThisTick(float counter, float mark) {
    return counter >= mark && counter - DELTA_TIME < mark;
}

inline bool crossedEvery(float counter, float interval) {
    return floorf(counter / interval) != floorf((counter - DELTA_TIME) / interval);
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
