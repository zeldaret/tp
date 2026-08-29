/**
 * jsystem_debug_pc.cpp
 *
 * PC stub implementations for JSystem debug features.
 */

#include <dolphin/types.h>

class JKRAramHeap {
public:
    static u32 getUsedSize(u8);
};

u32 JKRAramHeap::getUsedSize(u8) { return 0; }
