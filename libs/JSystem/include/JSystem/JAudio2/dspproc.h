#ifndef DSPPROC_H
#define DSPPROC_H

#include <dolphin/types.h>
#include <stdint.h>

void DSPReleaseHalt2(u32 msg);
#if PLATFORM_PC
void DsetupTable(u32 channelCount, uintptr_t channelBufferAddress, uintptr_t param_2,
                 uintptr_t param_3, uintptr_t param_4);
void DsetMixerLevel(f32 level);
void DsyncFrame2ch(u32 param_0, uintptr_t param_1, uintptr_t param_2);
void DsyncFrame4ch(u32 param_0, uintptr_t param_1, uintptr_t param_2, uintptr_t param_3,
                   uintptr_t param_4);
#else
void DsetupTable(u32 channelCount, u32 channelBufferAddress, u32 param_2, u32 param_3, u32 param_4);
void DsetMixerLevel(f32 level);
void DsyncFrame2ch(u32 param_0, u32 param_1, u32 param_2);
void DsyncFrame4ch(u32 param_0, u32 param_1, u32 param_2, u32 param_3, u32 param_4);
#endif

#endif /* DSPPROC_H */
