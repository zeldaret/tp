#ifndef C_COUNTER_H
#define C_COUNTER_H

#include <dolphin/types.h>
#include "global.h"

struct counter_class {
    u32 mCounter0;
    s32 mCounter1;
    u32 mTimer;
    f32 mCounter0Dt;
    f32 mTimerDt;
    f64 mCounter0Total;
};

extern counter_class g_Counter;

void cCt_Counter(int resetCounter1);

inline void cCt_execCounter() {
    g_Counter.mTimer++;
    g_Counter.mTimerDt = wrapAngle(g_Counter.mTimerDt + DELTA_TIME);
}

inline int counterPhase(f32 rate) {
    return (int)((f64)g_Counter.mCounter0Dt * rate);
}

inline int timerPhase(f32 rate) {
    return (int)((f64)g_Counter.mTimerDt * rate);
}

inline f32 counterCycle(f32 period) {
    f32 count = (f32)fmod(g_Counter.mCounter0Total, (f64)period);
    if (count < 0.0f) {
        count += period;
    }
    return count / period;
}

inline s16 dtStepS(f32 step) {
    if (DELTA_TIME == 1.0f) {
        return (s16)step;
    }
    f32 phase = g_Counter.mCounter0Dt - floorf(g_Counter.mCounter0Dt);
    return (s16)(floorf((phase + DELTA_TIME) * step) - floorf(phase * step));
}

#endif /* C_COUNTER_H */
