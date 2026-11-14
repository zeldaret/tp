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
};

extern counter_class g_Counter;

void cCt_Counter(int resetCounter1);

inline void cCt_execCounter() {
    g_Counter.mTimer++;
    g_Counter.mTimerDt = wrapAngle(g_Counter.mTimerDt + DELTA_TIME);
}

inline int counterPhase(f32 rate) {
    return (int)(g_Counter.mCounter0Dt * rate);
}

inline int timerPhase(f32 rate) {
    return (int)(g_Counter.mTimerDt * rate);
}

#endif /* C_COUNTER_H */
