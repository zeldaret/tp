/**
 * DynamicLink.cpp
 * REL Linking Manager
 */

#include "DynamicLink.h"
#include "JSystem/JKernel/JKRDvdRipper.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRFileCache.h"
#include "JSystem/JUtility/JUTConsole.h"
#include <cstdio>
#include "m_Do/m_Do_main.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"
#include "c/c_dylink.h"
#include "f_ap/f_ap_game.h"

DynamicModuleControlBase* DynamicModuleControlBase::mFirst;

DynamicModuleControlBase* DynamicModuleControlBase::mLast;

#if PLATFORM_WII || PLATFORM_SHIELD
JKRExpHeap* DynamicModuleControlBase::m_heap;
#endif

#if DEBUG
u8 DynamicModuleControlBase::verbose;
#endif

DynamicModuleControlBase::~DynamicModuleControlBase() {
    force_unlink();
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    }
    if (mFirst == this) {
        mFirst = mNext;
    }
    if (mLast == this) {
        mLast = mPrev;
    }
    mNext = NULL;
    mPrev = NULL;
}

DynamicModuleControlBase::DynamicModuleControlBase() {
    mLinkCount = 0;
    mDoLinkCount = 0;
    mNext = NULL;
    if (mFirst == NULL) {
        mFirst = this;
    }
    mPrev = mLast;
    if (mPrev != NULL) {
        mPrev->mNext = this;
    }
    mLast = this;
}

static void CheckMainThread() {
    OSThread* thread = OSGetCurrentThread();
    if (thread != &mainThread && cDyl_IsInitialized()) {
        OS_REPORT_ERROR("DynamicModuleControlBase::link not mainthread %08x\n", thread);
    }
}

BOOL DynamicModuleControlBase::link() {
    #if DEBUG
    CheckMainThread();
    #endif

    if (mLinkCount == 0) {
        do_load();
        if (do_link() == false) {
            return false;
        }
        if (mDoLinkCount < 0xFFFF) {
            mDoLinkCount++;
        }
    }

    JUT_ASSERT(135, mLinkCount < 65535);
    if (mLinkCount < 0xFFFF) {
        mLinkCount++;
    }
    return true;
}

BOOL DynamicModuleControlBase::unlink() {
    #if DEBUG
    CheckMainThread();
    #endif

    if (mLinkCount != 0) {
        mLinkCount--;
        if (mLinkCount == 0) {
            do_unlink();
            do_unload();
        }
    } else {
        OSReport_Warning("%08x DynamicModuleControlBase::unlink() mLinkCount id already zero.\n",
                         this);
    }
    return true;
}

BOOL DynamicModuleControlBase::load_async() {
    if (mLinkCount == 0) {
        return do_load_async();
    }
    return true;
}

bool DynamicModuleControlBase::force_unlink() {
    if (mLinkCount != 0) {
        mLinkCount = 0;
        do_unlink();
    }
    return true;
}

void DynamicModuleControlBase::dump() {
    DynamicModuleControlBase* var_r29;
    DynamicModuleControlBase* current = getFirstClass();
    size_t totalSize = 0;

    JUTReportConsole_f("\nDynamicModuleControlBase::dump()\n");
    JUTReportConsole_f("Do  Lnk Size      Name\n");

    while (current != NULL) {
        var_r29 = current;
        u32 doLinkCount = var_r29->getDoLinkCount();
        u32 linkCount = var_r29->getLinkCount();
        if (doLinkCount != 0 || linkCount != 0) {
            u32 size = var_r29->getModuleSize();
            const char* name = var_r29->getModuleName();
            if (size < 0xFFFFFFFF) {
                name = (name != NULL) ? name : "(Null)";
                const char* type = var_r29->getModuleTypeString();
                JUTReportConsole_f("%3d%3d%5.1f %05x %-4s %-24s ", doLinkCount, linkCount,
                                   size / 1024.0f, size, type, name);
                totalSize = totalSize + size;
            } else {
                name = (name != NULL) ? name : "(Null)";
                const char* type = var_r29->getModuleTypeString();
                JUTReportConsole_f("%3d%3d ???? ????? %-4s %-24s ", doLinkCount, linkCount, type,
                                   name);
            }
            var_r29->dump2();
            JUTReportConsole_f("\n");
        }
        current = current->getNextClass();
    }

    JUTReportConsole_f("TotalSize %6.2f %06x\n\n", totalSize / 1024.0f, totalSize);
}

#if DEBUG
void DynamicModuleControlBase::resetDoLinkCount() {
    for (DynamicModuleControlBase* current = getFirstClass(); current != NULL; current = current->getNextClass()) {
        DynamicModuleControlBase* var_r29 = current;
        var_r29->mDoLinkCount = 0;
    }
}

void DynamicModuleControlBase::dumpTag() {
    for (DynamicModuleControlBase* current = getFirstClass(); current != NULL; current = current->getNextClass()) {
        DynamicModuleControlBase* var_r29 = current;
        int count = var_r29->getLinkCount();
        if (count != 0) {
            int size = var_r29->getModuleSize();
            const char* name = var_r29->getModuleName();
            fapGm_dataMem::printfTag(1, 11, 10, name != NULL ? name : "(Null)", NULL, size, NULL, NULL);
        }
    }
}

void DynamicModuleControlBase::dump(char* param_0) {
    DynamicModuleControlBase* current = getFirstClass();
    sprintf(param_0 + strlen(param_0), ",ダイナミックリンクプログラム名,サイズ\n");
    
    for (; current != NULL; current = current->getNextClass()) {
        DynamicModuleControlBase* var_r28 = current;
        int count = var_r28->getLinkCount();
        if (count != 0) {
            int size = var_r28->getModuleSize();
            const char* name = var_r28->getModuleName();
            sprintf(param_0 + strlen(param_0), ",%s,%d,\n", name != NULL ? name : "(Null)", size);
        }
    }

    sprintf(param_0 + strlen(param_0), "\n");
}
#endif

#if PLATFORM_WII || PLATFORM_SHIELD
JKRHeap* DynamicModuleControlBase::createHeap(u32 i_heapSize, JKRHeap* i_heap) {
    JUT_ASSERT(354, m_heap == NULL || i_heapSize == 0);
    
    m_heap = JKRExpHeap::create(i_heapSize, i_heap, true);
    m_heap->setAllocationMode(JKRExpHeap::ALLOC_MODE_1);
    return m_heap;
}

JKRExpHeap* DynamicModuleControlBase::getHeap() {
    JKRExpHeap* heap = m_heap;
    return heap;
}
#endif

DynamicModuleControl::DynamicModuleControl(char const* name) {
    mModule = NULL;
    mBss = NULL;
    unk_24 = 0;
    mName = name;
    mResourceType = 0;
    unk_33 = 0;
    mChecksum = 0;
    mSize = 0;
    mAsyncLoadCallback = NULL;
}

u32 DynamicModuleControl::sAllocBytes;

JKRArchive* DynamicModuleControl::sArchive;

JKRFileCache* DynamicModuleControl::sFileCache;

JKRArchive* DynamicModuleControl::mountCallback(void* param_0) {
#if PLATFORM_WII || PLATFORM_SHIELD
    #if VERSION == VERSION_SHIELD_DEBUG
    #define REL_PATH     "/rel/RVL/Debug"
    #define REL_ARC_PATH "RELSD.arc"
    #else
    #define REL_PATH     "/rel/Rfinal/Release"
    #define REL_ARC_PATH "RELS.arc"
    #endif

    JKRExpHeap* heap = m_heap;
    sFileCache = JKRMountDvdDrive(REL_PATH, heap, NULL);
    JKRArchive* archive = JKRMountArchive(REL_ARC_PATH, JKRArchive::MOUNT_COMP, heap,
                                          JKRArchive::MOUNT_DIRECTION_HEAD);
    sArchive = archive;

    if (sArchive == NULL) {
        #if VERSION != VERSION_SHIELD_DEBUG
        // "Mount failure, but if the archive isn't created, it was too slow %s\n"
        OSReport_Warning("マウント失敗ですが単にアーカイブを作ってないだけなら遅いだけです %s\n",
                         REL_ARC_PATH);
        #endif
    }
    return sArchive;
    #undef REL_PATH
#else
    JKRExpHeap* heap = mDoExt_getArchiveHeap();
    sFileCache = JKRMountDvdDrive("/rel/Final/Release", heap, NULL);
    sArchive = JKRMountArchive("RELS.arc", JKRArchive::MOUNT_COMP, heap,
                               JKRArchive::MOUNT_DIRECTION_HEAD);
    if (sArchive == NULL) {
        // "Mount failure, but if the archive isn't created, it was too slow %s\n"
        OSReport_Warning("マウント失敗ですが単にアーカイブを作ってないだけなら遅いだけです %s\n",
                         "RELS.arc");
    }
    return sArchive;
#endif
}

bool DynamicModuleControl::initialize() {
    sFileCache = NULL;
    sAllocBytes = 0;
    sArchive = NULL;
    mountCallback(NULL);
    return true;
}

bool DynamicModuleControl::callback(void* moduleControlPtr) {
    DynamicModuleControl* moduleControl = (DynamicModuleControl*)moduleControlPtr;
    return moduleControl->do_load();
}

static u32 calcSum2(u16 const* data, u32 size) {
    u32 sum = 0;
    while (size > 0) {
        sum = sum + *data;
        size = size - 2;
        data++;
    }
    return sum;
}

bool DynamicModuleControl::do_load() {
    if (mModule != NULL) {
        return true;
    }

    #if PLATFORM_WII || PLATFORM_SHIELD
    JKRExpHeap* heap = m_heap;
    #else
    JKRExpHeap* heap = mDoExt_getArchiveHeap();
    #endif

    s32 i = 0;
    while (true) {
        if (mModule != NULL) {
            JKRFree(mModule);
            mModule = NULL;
        }

        #if DEBUG
        #define REL_NAME_FMT "%sD.rel"
        #else
        #define REL_NAME_FMT "%s.rel"
        #endif

        char buffer[64];
        snprintf(buffer, 64, REL_NAME_FMT, mName);
        if (mModule == NULL && sArchive != NULL) {
            if (mModule == NULL) {
                mModule = (OSModuleHeader*)JKRGetResource('MMEM', buffer, sArchive);
                if (mModule != NULL) {
                    mResourceType = 1;
                }
            }
            if (mModule == NULL) {
                mModule = (OSModuleHeader*)JKRGetResource('AMEM', buffer, sArchive);
                if (mModule != NULL) {
                    mResourceType = 2;
                }
            }
            if (mModule == NULL) {
                mModule = (OSModuleHeader*)JKRGetResource('DMEM', buffer, sArchive);
                if (mModule != NULL) {
                    mResourceType = 3;
                }
            }
        }

        if (mModule != NULL) {
            mSize = sArchive->getExpandedResSize(mModule);
            JKRDetachResource(mModule, NULL);
        } else {
            if (mModule == NULL) {
                #if VERSION == VERSION_SHIELD_DEBUG
                #define REL_PATH "/rel/RVL/Debug/%sD.rel"
                #elif PLATFORM_WII || PLATFORM_SHIELD
                #define REL_PATH "/rel/Rfinal/Release/%s.rel"
                #else
                #define REL_PATH "/rel/Final/Release/%s.rel"
                #endif

                snprintf(buffer, 64, REL_PATH, mName);
                OS_REPORT("\x1b[34m<DVD> dynamicLink(%s)\n\x1b[m", buffer);
                mModule = (OSModuleHeader*)JKRDvdToMainRam(
                    buffer, NULL, EXPAND_SWITCH_UNKNOWN1, NULL, heap,
                    JKRDvdRipper::ALLOC_DIRECTION_FORWARD, 0, NULL, NULL);
                if (mModule != 0) {
                    mSize = 0;
                    mResourceType = 7;
                    OS_REPORT("\x1b[32mgetResource %s from DVD(DvdToMainRam) file\n\x1b[m", buffer);
                }
            }
            if (mModule == NULL && sFileCache != NULL) {
                mModule = (OSModuleHeader*)sFileCache->getResource('rels', buffer);
                if (mModule != NULL) {
                    mSize = 0;
                    mResourceType = 11;
                    JKRDetachResource(mModule, NULL);
                    OS_REPORT("\x1b[32mgetResource %s from DVD(FileCache) file\n\x1b[m", buffer);
                }
            }
        }

        if (mModule == NULL) {
            // "DynamicModuleControl::do_load() Resource load failure [%s]\n"
            OSReport_Error(
                "\x44\x79\x6E\x61\x6D\x69\x63\x4D\x6F\x64\x75\x6C\x65\x43\x6F\x6E\x74\x72\x6F\x6C"
                "\x3A\x3A\x64\x6F\x5F\x6C\x6F\x61\x64\x28\x29\x20\x83\x8A\x83\x5C\x81\x5B\x83\x58"
                "\x93\xC7\x82\xDD\x8D\x9E\x82\xDD\x8E\xB8\x94\x73\x20\x5B\x25\x73\x5D\x0A",
                mName);
            return false;
        }

        if (mSize > 0) {
            u32 sum = calcSum2((u16*)mModule, mSize);
            if (unk_33 == 0) {
                mChecksum = sum;
                OS_REPORT("DynamicModuleControl::do_load() チェックサム計算 %04x [%s]\n", mChecksum, mName);
                unk_33++;
            } else {
                u32 newsum = sum & 0xFFFF;
                if (newsum != mChecksum) {
                    OSReport_Error(
                        // "DynamicModuleControl::do_load() Checksum Error %04x %04x[%s]\n"
                        "DynamicModuleControl::do_load() チェックサムエラー %04x %04x[%s]\n",
                        newsum, mChecksum, mName);
                    unk_33 = 0;
                    i++;
                    if (i >= 3) {
                        return false;
                    }
                } else {
                    if (unk_33 < 0xFF) {
                        unk_33++;
                    }
                    break;
                }
            }
        } else {
            if (unk_33 < 0xFF) {
                unk_33++;
            }
            break;
        }
    }

    return true;
}

BOOL DynamicModuleControl::do_load_async() {
    if (mAsyncLoadCallback == NULL) {
        if (mModule != NULL) {
            return true;
        }
        mAsyncLoadCallback = mDoDvdThd_callback_c::create((mDoDvdThd_callback_func)DynamicModuleControl::callback, this);
        if (mAsyncLoadCallback == NULL) {
            OSReport_Error(
                // "DynamicModuleControl::do_load_async() async load callback entry failure [%s]\n"
                "DynamicModuleControl::do_load_async() 非同期読み込みコールバック登録失敗 [%s]\n",
                mName);
        }
    }
    if (mAsyncLoadCallback != NULL && mAsyncLoadCallback->sync()) {
        mAsyncLoadCallback->destroy();
        mAsyncLoadCallback = NULL;
        return true;
    } else {
        return false;
    }
}

bool DynamicModuleControl::do_unload() {
    if (mModule != NULL) {
        JKRFree(mModule);
        mModule = NULL;
    }
    return true;
}

void DynamicModuleControl::dump2() {
    if (mModule != NULL) {
        OSSectionInfo* section = (OSSectionInfo*)mModule->info.sectionInfoOffset;
        OSSectionInfo* section2 = section + 1;
        u32 offset = section2->offset & ~(1);
        OSReport("%08x-%08x %08x %08x", mModule, offset, offset + section2->size);
    }
}

BOOL DynamicModuleControl::do_link() {
    OSTime var_r25 = OSGetTime();

    if (mModule == NULL) {
        do_load();
    }

    if (mModule != NULL) {
        JUT_ASSERT(777, mModule->info.sectionInfoOffset < 0x80000000);
        JUT_ASSERT(779, (u32)mModule + mModule->fixSize < 0x82000000);

        OSTime sp2C = OSGetTime() - var_r25;
        var_r25 = OSGetTime();

        BOOL linkResult = FALSE;
        if (mModule->info.version >= 3) {
            void* bss;
            u32 fixSize = mModule->fixSize;
            u32 fixSize2 = (fixSize + 0x1f) & ~0x1f;
            bss = (void*)((u32)mModule + fixSize2);
            s32 size = JKRGetMemBlockSize(NULL, mModule);
            s32 result;

            if (size < 0) {
                bss = JKRAlloc(mModule->bssSize, 0x20);
                if (bss == NULL) {
                    // "BSS Memory allocation failed\n"
                    OSReport_Error("BSSメモリ確保失敗\n");
                    goto error;
                }
                mBss = bss;
                linkResult = OSLink(&mModule->info, bss);
                if (linkResult == FALSE) {
                    // "link failed\n"
                    OSReport_Error("リンク失敗\n");
                    goto error;
                }
            } else {
                if (fixSize2 + mModule->bssSize < size) {
                    linkResult = OSLinkFixed(&mModule->info, bss);
                    if (linkResult == FALSE) {
                        // "link failed\n"
                        OSReport_Error("リンク失敗\n");
                        goto error;
                    }
                    result = JKRResizeMemBlock(NULL, mModule, fixSize2 + mModule->bssSize);
                    if (result < 0) {
                        // "Module size (resize) failed\n"
                        OSReport_Error("モジュールリサイズ(縮小)失敗\n");
                    }
                } else {
                    result = JKRResizeMemBlock(NULL, mModule, fixSize2 + mModule->bssSize);
                    if (result > 0) {
                        linkResult = OSLinkFixed(&mModule->info, bss);
                        if (linkResult == FALSE) {
                            // "link failed\n"
                            OSReport_Error("リンク失敗\n");
                            goto error;
                        }
                    } else {
                        bss = JKRAlloc(mModule->bssSize, 0x20);
                        if (bss == NULL) {
                            // "BSS Memory allocation failure [%x]\n"
                            OSReport_Error("BSSメモリ確保失敗 [%x]\n", mModule->bssSize);
                            goto error;
                        }
                        mBss = bss;
                        linkResult = OSLinkFixed(&mModule->info, bss);
                        if (linkResult == FALSE) {
                            // "link failed\n"
                            OSReport_Error("リンク失敗\n");
                            goto error;
                        }
                        result = JKRResizeMemBlock(NULL, mModule, fixSize);
                        if (result < 0) {
                            // "Module size (resize) failed\n"
                            OSReport_Error("モジュールリサイズ(縮小)失敗\n");
                        }
                    }
                }
            }
        } else {
            JUT_ASSERT(861, FALSE);
        }

        OSTime sp24 = OSGetTime() - var_r25;
        sAllocBytes = sAllocBytes + getModuleSize();
        var_r25 = OSGetTime();

        unk_24 = ((u32(*)())mModule->prolog)();
        OSTime sp1C = OSGetTime() - var_r25;
        return TRUE;
    }

error:
    unk_33 = 0;
    if (mBss != NULL) {
        JKRFree(mBss);
        mBss = NULL;
    }
    if (mModule != NULL) {
        JKRFree(mModule);
        mModule = NULL;
    }
    return FALSE;
}

bool DynamicModuleControl::do_unlink() {
    OSTime var_r30 = OSGetTime();
    ((void (*)())mModule->epilog)();
    OSTime var_r28 = OSGetTime();
    OSTime var_r25 = var_r28 - var_r30;
    var_r30 = var_r28;

    BOOL unlink = OSUnlink(&mModule->info);
    OSTime var_r23 = OSGetTime() - var_r30;

    if (unlink == FALSE) {
        // "Unlink failed mModule=%08x mBss=%08x\n"
        OSReport_Error("アンリンク失敗 mModule=%08x mBss=%08x\n", mModule, mBss);
        return false;
    }

    sAllocBytes = sAllocBytes - getModuleSize();

    if (mBss != NULL) {
        JKRFree(mBss);
        mBss = NULL;
    }

    do_unload();
    return true;
}

int DynamicModuleControl::getModuleSize() const {
    if (mModule != NULL) {
        u32 size = JKRGetMemBlockSize(NULL, mModule);
        u32 var_r27 = mBss != NULL ? JKRGetMemBlockSize(NULL, mBss) : 0;
        return size + mModule->bssSize;
    } else {
        return 0;
    }
}

const char* DynamicModuleControl::getModuleTypeString() const {
    static const char* strings[4] = {"????", "MEM", "ARAM", "DVD"};
    return strings[mResourceType & 3];
}

extern "C" void ModuleProlog() {
    /* empty function */
}

extern "C" void ModuleEpilog() {
    /* empty function */
}

extern "C" void ModuleUnresolved() {
    // "\nError: Unlinked function was called.\n"
    OSReport_Error("\nError: リンクされていない関数が呼び出されました.\n");
    OSReport_Error("Address:      Back Chain    LR Save\n");

    u32 i = 0;
    u32* stackPtr = (u32*)OSGetStackPointer();
    u32 var_r28 = (u32)stackPtr;
    while ((stackPtr != NULL) && ((u32)stackPtr != 0xFFFFFFFF) && (i++ < 0x10)) {
        OSReport_Error("0x%08x:   0x%08x    0x%08x\n", stackPtr, *stackPtr, *(stackPtr + 1));
        stackPtr = (u32*)*stackPtr;
    }

    OSReport_Error("\n");
}

extern "C" void ModuleConstructorsX(void (*const *_ctors)()) {
    JUT_ASSERT(993, _ctors);

    while (*_ctors != 0) {
        (**_ctors)();
        _ctors++;
    }
}

extern "C" void ModuleDestructorsX(void (*const *_dtors)()) {
    JUT_ASSERT(1007, _dtors);

    while (*_dtors != 0) {
        (**_dtors)();
        _dtors++;
    }
}
