#ifndef _delta_time_h_
#define _delta_time_h_

#if PLATFORM_PC && defined(__cplusplus)
#include "cr/core/frames/vdt.hpp"
#elif !defined(DELTA_TIME)
#define DELTA_TIME 1.0f
#endif

#ifdef __cplusplus
inline float countDown(float timer) {
    return timer > DELTA_TIME ? timer - DELTA_TIME : 0.0f;
}
#endif

#endif
