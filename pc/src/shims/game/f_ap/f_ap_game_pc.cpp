/**
 * f_ap_game_debug_pc.cpp
 *
 * PC stub implementations for game framework debug features.
 */

#include <dolphin/types.h>
#include "f_ap/f_ap_game.h"

// fapGm_HIO_c CPU timer debug variables
#if DEBUG
u8 fapGm_HIO_c::m_CpuTimerOn = 0;
u8 fapGm_HIO_c::m_CpuTimerOff = 0;
u8 fapGm_HIO_c::m_CpuTimerStart = 0;
u32 fapGm_HIO_c::m_CpuTimerTick = 0;
#endif

// Print errors counter
u32 print_errors = 0;
