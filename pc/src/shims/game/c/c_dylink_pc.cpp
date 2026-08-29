/**
 * c_dylink_pc.cpp
 *
 * PC stub implementations for DynamicLink module system.
 * GameCube/Wii use REL modules for dynamic loading; PC doesn't need this.
 */

#include "DynamicLink.h"

DynamicModuleControlBase* DynamicModuleControlBase::mFirst = nullptr;
DynamicModuleControlBase* DynamicModuleControlBase::mLast = nullptr;

#if DEBUG
u8 DynamicModuleControlBase::verbose = 0;
#endif

#if PLATFORM_WII || PLATFORM_SHIELD
JKRHeap* DynamicModuleControlBase::m_heap = nullptr;
#endif

u32 DynamicModuleControl::sAllocBytes = 0;
JKRArchive* DynamicModuleControl::sArchive = nullptr;
JKRFileCache* DynamicModuleControl::sFileCache = nullptr;

JKRHeap* DynamicModuleControlBase::createHeap(u32 size, JKRHeap* parent) {
    // PC doesn't use dynamic module loading, return nullptr
    (void)size;
    (void)parent;
    return nullptr;
}

void DynamicModuleControlBase::dump(char* buffer) {
    // No-op on PC
    (void)buffer;
}
