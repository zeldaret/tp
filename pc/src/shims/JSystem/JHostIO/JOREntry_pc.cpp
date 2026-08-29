/**
 * jor_init_pc.cpp
 *
 * PC stub implementations for JOR (JSystem Host IO) init functions.
 */

#include <dolphin/types.h>

// JORInit stub - HIO2 devkit initialization
void JORInit() {
    // No-op on PC - HIO2 USB debugger not available
}

// l_HIO_before stub - used by d_a_alink HIO debug data
extern "C" {
    void* l_HIO_before = nullptr;
}
