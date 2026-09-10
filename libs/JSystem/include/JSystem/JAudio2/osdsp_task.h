#ifndef OSDSP_TASK_H
#define OSDSP_TASK_H

#include <dolphin/dsp.h>
#include <stdint.h>

extern DSPTaskInfo* DSP_prior_task;

#if PLATFORM_PC
void DsyncFrame2(u32 param_0, uintptr_t param_1, uintptr_t param_2);
#else
void DsyncFrame2(u32 param_0, u32 param_1, u32 param_2);
#endif

#endif /* OSDSP_TASK_H */
