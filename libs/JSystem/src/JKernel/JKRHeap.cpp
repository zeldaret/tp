/**
 * JKRHeap.cpp
 * JSystem Heap Framework
 */

// Credits to Dusklight for the base implementation
// https://github.com/TwilitRealm/dusklight/blob/a775418c667f748724c24283b9bad62ebe2dc48b/libs/JSystem/src/JKernel/JKRHeap.cpp

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JKernel/JKRHeap.h"

#if PLATFORM_PC
#include <algorithm>
#include <mutex>
#include <thread>
#include "rainfall/heap_diag.h"
#endif

#include <cassert>

#include "JSystem/JUtility/JUTAssert.h"
#include "JSystem/JUtility/JUTException.h"
#ifdef __MWERKS__
#include <stdint.h>
#else
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#endif
#include <cstring>
#include <dolphin/os.h>

#if DEBUG
u8 JKRValue_DEBUGFILL_NOTUSE = 0xFD;
u8 JKRValue_DEBUGFILL_NEW = 0xCD;
u8 JKRValue_DEBUGFILL_DELETE = 0xDD;
#endif

#if PLATFORM_PC
void JKRHeap_releaseFallbackBlocks(JKRHeap* owner);
#endif

bool JKRHeap::sDefaultFillFlag = true;

JKRHeap* JKRHeap::sSystemHeap;

#if PLATFORM_PC
// JSystem normally has a thread switch callback to track the correct heap.
// We can't do this as we're (currently) using true OS threads. So use a true thread local.
// On Linux/GCC, thread_local in a shared library requires global-dynamic TLS model
// (the default local-exec is incompatible with -fPIC). MSVC and macOS/Clang handle this automatically.
#if defined(__GNUC__) && !defined(__clang__) && !defined(_MSC_VER)
#define TLS_GLOBAL_DYNAMIC __attribute__((tls_model("global-dynamic")))
#else
#define TLS_GLOBAL_DYNAMIC
#endif
static thread_local TLS_GLOBAL_DYNAMIC JKRHeap* sCurrentHeap;
#else
JKRHeap* JKRHeap::sCurrentHeap;
#endif

JKRHeap* JKRHeap::sRootHeap;

#if PLATFORM_WII || PLATFORM_SHIELD
JKRHeap* JKRHeap::sRootHeap2;
#endif

JKRErrorHandler JKRHeap::mErrorHandler;

static bool data_80451380;

JKRHeap::JKRHeap(void* data, u32 size, JKRHeap* parent, bool errorFlag)
    : JKRDisposer(), mChildTree(this), mDisposerList() {
    OSInitMutex(&mMutex);
    mSize = size;
    mStart = (u8*)data;
    mEnd = (u8*)data + size;

    if (parent == NULL) {
        becomeSystemHeap();
        becomeCurrentHeap();
    } else {
        parent->mChildTree.appendChild(&mChildTree);

        if (sSystemHeap == sRootHeap) {
            becomeSystemHeap();
        }

        if (sCurrentHeap == sRootHeap) {
            becomeCurrentHeap();
        }
    }

    mErrorFlag = errorFlag;
    if (mErrorFlag == true && mErrorHandler == NULL) {
        mErrorHandler = JKRDefaultMemoryErrorRoutine;
    }

    mDebugFill = sDefaultFillFlag;
    mCheckMemoryFilled = data_80451380;
    mInitFlag = false;

#if PLATFORM_PC
    memset(mName, 0, sizeof(mName));
#endif
}

JKRHeap::~JKRHeap() {
#if PLATFORM_PC
    JKRHeap_releaseFallbackBlocks(this);
#endif

    mChildTree.getParent()->removeChild(&mChildTree);
    JSUTree<JKRHeap>* nextRootHeap = sRootHeap->mChildTree.getFirstChild();

    if (sCurrentHeap == this) {
        sCurrentHeap = !nextRootHeap ? sRootHeap : nextRootHeap->getObject();
    }

    if (sSystemHeap == this) {
        sSystemHeap = !nextRootHeap ? sRootHeap : nextRootHeap->getObject();
    }
}

void* JKRHeap::mCodeStart;

void* JKRHeap::mCodeEnd;

void* JKRHeap::mUserRamStart;

void* JKRHeap::mUserRamEnd;

u32 JKRHeap::mMemorySize;

JKRHeap::JKRAllocCallback JKRHeap::sAllocCallback;

JKRHeap::JKRFreeCallback JKRHeap::sFreeCallback;

bool JKRHeap::initArena(char** memory, u32* size, int maxHeaps) {
    void* arenaLo = OSGetArenaLo();
    void* arenaHi = OSGetArenaHi();

    OSReport("[JKRHeap] initArena: Lo=%p Hi=%p Size=0x%X\n", arenaLo, arenaHi,
             (uintptr_t)arenaHi - (uintptr_t)arenaLo);

    if (arenaLo == arenaHi)
        return false;

#ifdef PLATFORM_PC
    // PC: Simple arena setup without GameCube-specific memory management
    arenaLo = (void*)ALIGN_NEXT((uintptr_t)arenaLo, 0x20);
    arenaHi = (void*)ALIGN_PREV((uintptr_t)arenaHi, 0x20);

    mCodeStart = nullptr;
    mCodeEnd = nullptr;
    mUserRamStart = arenaLo;
    mUserRamEnd = arenaHi;
    mMemorySize = (uintptr_t)arenaHi - (uintptr_t)arenaLo;

    *memory = (char*)arenaLo;
    *size = (uintptr_t)arenaHi - (uintptr_t)arenaLo;
    return true;
#else
    arenaLo = OSInitAlloc(arenaLo, arenaHi, maxHeaps);
    arenaLo = (void*)ALIGN_NEXT((uintptr_t)arenaLo, 0x20);
    arenaHi = (void*)ALIGN_PREV((uintptr_t)arenaHi, 0x20);

    OSBootInfo* codeStart = (OSBootInfo*)OSPhysicalToCached(0);
    mCodeStart = codeStart;
    mCodeEnd = arenaLo;

    mUserRamStart = arenaLo;
    mUserRamEnd = arenaHi;
    mMemorySize = codeStart->memorySize;

    OSSetArenaLo(arenaHi);
    OSSetArenaHi(arenaHi);

    *memory = (char*)arenaLo;
    *size = (uintptr_t)arenaHi - (uintptr_t)arenaLo;
    return true;
#endif
}

#if PLATFORM_WII || PLATFORM_SHIELD
bool JKRHeap::initArena2(char** memory, u32* size, int maxHeaps) {
    void* arenaLo = OSGetMEM2ArenaLo();
    void* arenaHi = OSGetMEM2ArenaHi();
#if !PLATFORM_GCN
    OSReport("original arenaLo = %p arenaHi = %p\n", arenaLo, arenaHi);
#endif
    if (arenaLo == arenaHi) {
        return false;
    }
    arenaLo = (void*)0x91100000;
    arenaHi = (void*)ALIGN_PREV(uintptr_t(arenaHi), 32);
    OSSetMEM2ArenaLo(arenaHi);
    OSSetMEM2ArenaHi(arenaHi);
    *memory = (char*)arenaLo;
    *size = uintptr_t(arenaHi) - uintptr_t(arenaLo);
    return true;
}
#endif

JKRHeap* JKRHeap::becomeSystemHeap() {
    JKRHeap* prev = sSystemHeap;
    sSystemHeap = this;
    return prev;
}

JKRHeap* JKRHeap::becomeCurrentHeap() {
    JKRHeap* prev = sCurrentHeap;
    sCurrentHeap = this;
    return prev;
}

void JKRHeap::destroy() {
    do_destroy();
}

static void dummy1(JKRHeap* heap) {
    JUT_ASSERT(0, heap != 0);
}

void* JKRHeap::alloc(u32 size, int alignment, JKRHeap* heap) {
    if (heap != NULL) {
        return heap->alloc(size, alignment);
    }

    if (sCurrentHeap != NULL) {
        return sCurrentHeap->alloc(size, alignment);
    }

    return NULL;
}

void* JKRHeap::alloc(u32 size, int alignment) {
    if (mInitFlag) {
        JUT_WARN(393, "alloc %x byte in heap %x", size, this);
    }
    void* mem = do_alloc(size, alignment);
#if DEBUG
    if (sAllocCallback) {
        sAllocCallback(size, alignment, this, mem);
    }
#endif
    return mem;
}

void JKRHeap::free(void* ptr, JKRHeap* heap) {
    if (!heap) {
        heap = findFromRoot(ptr);
        if (!heap)
            return;
    }

    heap->free(ptr);
}

void JKRHeap::free(void* ptr) {
    if (mInitFlag) {
        JUT_WARN(441, "free %x in heap %x", ptr, this);
    }
#if DEBUG
    if (sFreeCallback) {
        sFreeCallback(ptr, this);
    }
#endif
    do_free(ptr);
}

void JKRHeap::callAllDisposer() {
    JSUListIterator<JKRDisposer> iterator;

    while ((iterator = mDisposerList.getFirst()) != mDisposerList.getEnd()) {
        iterator->~JKRDisposer();
    }
}

void JKRHeap::freeAll() {
    if (mInitFlag) {
        JUT_WARN(493, "freeAll in heap %x", this);
    }
    do_freeAll();
}

void JKRHeap::freeTail() {
    if (mInitFlag) {
        JUT_WARN(507, "freeTail in heap %x", this);
    }
    do_freeTail();
}

static void dummy2() {
    OS_REPORT("fillFreeArea in heap %x");
}

s32 JKRHeap::resize(void* ptr, u32 size, JKRHeap* heap) {
    if (!heap) {
        heap = findFromRoot(ptr);
        if (!heap)
            return -1;
    }

    return heap->resize(ptr, size);
}

s32 JKRHeap::resize(void* ptr, u32 size) {
    if (mInitFlag) {
        JUT_WARN(567, "resize block %x into %x in heap %x", ptr, size, this);
    }
    return do_resize(ptr, size);
}

s32 JKRHeap::getSize(void* ptr, JKRHeap* heap) {
    if (!heap) {
        heap = findFromRoot(ptr);
        if (!heap)
            return -1;
    }

    return heap->getSize(ptr);
}

s32 JKRHeap::getSize(void* ptr) {
    return do_getSize(ptr);
}

s32 JKRHeap::getFreeSize() {
    return do_getFreeSize();
}

void* JKRHeap::getMaxFreeBlock() {
    return do_getMaxFreeBlock();
}

s32 JKRHeap::getTotalFreeSize() {
    return do_getTotalFreeSize();
}

s32 JKRHeap::changeGroupID(u8 groupID) {
    if (mInitFlag) {
        JUT_WARN(646, "change heap ID into %x in heap %x", groupID, this);
    }
    return do_changeGroupID(groupID);
}

u8 JKRHeap::getCurrentGroupId() {
    return do_getCurrentGroupId();
}

u32 JKRHeap::getMaxAllocatableSize(int alignment) {
    int align = alignment < 0 ? -alignment : alignment;
    if (align < 4) {
        align = 4;
    }
    uintptr_t maxFreeBlock = (uintptr_t)getMaxFreeBlock();
    if (!maxFreeBlock) {
        return 0;
    }
    uintptr_t content = maxFreeBlock + sizeof(void*) * 2;
    uintptr_t ptrOffset = ALIGN_PREV(align - 1 + content, align) - content;
    s32 freeSize = getFreeSize();
    if (freeSize <= (s32)ptrOffset) {
        return 0;
    }
    return ALIGN_PREV((u32)(freeSize - ptrOffset), align);
}

JKRHeap* JKRHeap::findFromRoot(void* ptr) {
    if (sRootHeap == NULL) {
        return NULL;
    }

    if (sRootHeap->mStart <= ptr && ptr < sRootHeap->mEnd) {
        return sRootHeap->find(ptr);
    }
#if PLATFORM_WII || PLATFORM_SHIELD
    if (sRootHeap2->mStart <= ptr && ptr < sRootHeap2->mEnd) {
        return sRootHeap2->find(ptr);
    }
#endif
    return sRootHeap->findAllHeap(ptr);
}

JKRHeap* JKRHeap::find(void* memory) const {
    if (mStart <= memory && memory < mEnd) {
        if (mChildTree.getNumChildren() != 0) {
            for (JSUTreeIterator<JKRHeap> iterator(mChildTree.getFirstChild());
                 iterator != mChildTree.getEndChild(); ++iterator)
            {
                JKRHeap* result = iterator->find(memory);
                if (result) {
                    return result;
                }
            }
        }

        return const_cast<JKRHeap*>(this);
    }

    return NULL;
}

JKRHeap* JKRHeap::findAllHeap(void* ptr) const {
    if (mChildTree.getNumChildren() != 0) {
        for (JSUTreeIterator<JKRHeap> iterator(mChildTree.getFirstChild());
             iterator != mChildTree.getEndChild(); ++iterator)
        {
            JKRHeap* result = iterator->findAllHeap(ptr);

            if (result) {
                return result;
            }
        }
    }

    if (mStart <= ptr && ptr < mEnd) {
        return const_cast<JKRHeap*>(this);
    }

    return NULL;
}

void JKRHeap::dispose_subroutine(uintptr_t begin, uintptr_t end) {
    JSUListIterator<JKRDisposer> next_iterator((JSULink<JKRDisposer>*)NULL);
    JSUListIterator<JKRDisposer> it = mDisposerList.getFirst();
    while (it != mDisposerList.getEnd()) {
        JKRDisposer* disposer = it.getObject();

        if ((void*)begin <= disposer && disposer < (void*)end) {
            it->~JKRDisposer();

            if (next_iterator == JSUListIterator<JKRDisposer>((JSULink<JKRDisposer>*)NULL)) {
                it = mDisposerList.getFirst();
                continue;
            }
            it = next_iterator;
            it++;
            continue;
        }
        next_iterator = it;
        it++;
    }
}

bool JKRHeap::dispose(void* ptr, u32 size) {
    dispose_subroutine((uintptr_t)ptr, (uintptr_t)ptr + size);
    return false;
}

void JKRHeap::dispose(void* begin, void* end) {
    dispose_subroutine((uintptr_t)begin, (uintptr_t)end);
}

void JKRHeap::dispose() {
    JSUListIterator<JKRDisposer> iterator;
    while ((iterator = mDisposerList.getFirst()) != mDisposerList.getEnd()) {
        iterator->~JKRDisposer();
    }
}

void JKRHeap::copyMemory(void* dst, void* src, u32 size) {
    u32 count = (size + 3) / 4;

    u32* dst_32 = (u32*)dst;
    u32* src_32 = (u32*)src;
    while (count-- > 0) {
        *dst_32++ = *src_32++;
    }
}

void JKRDefaultMemoryErrorRoutine(void* heap, u32 size, int alignment) {
    OS_REPORT("Error: Cannot allocate memory %d(0x%x)byte in %d byte alignment from %08x\n", size,
             size, alignment, heap);
#if PLATFORM_GCN
    JUTException::panic(__FILE__, 831, "abort\n");
#else
    JUTException::panic(__FILE__, 912, "abort\n");
#endif
}

bool JKRHeap::setErrorFlag(bool errorFlag) {
    bool prev = mErrorFlag;
    mErrorFlag = errorFlag;
    return prev;
}

JKRErrorHandler JKRHeap::setErrorHandler(JKRErrorHandler errorHandler) {
    JKRErrorHandler prev = mErrorHandler;

    mErrorHandler = !errorHandler ? JKRDefaultMemoryErrorRoutine : errorHandler;

    return prev;
}

void JKRHeap::fillMemory(u8* dst, u32 size, u8 val) {
    uintptr_t ptr = uintptr_t(dst);
    memset(dst, val, size);
    DCFlushRange((void*)ALIGN_PREV(ptr, 32), ALIGN_NEXT(size, 32));
}

bool JKRHeap::checkMemoryFilled(u8* mem, u32 size, u8 val) {
    void* ptr = mem;
    bool result = true;
    for (int i = 0; i < size; i++) {
        if (val == mem[i]) {
            continue;
        }
        result = false;
        if (fillcheck_dispcount <= 0) {
            continue;
        }
        fillcheck_dispcount--;
        JUT_WARN(999, "**** checkMemoryFilled:\n address %08x size %x:\n (%08x = %02x)\n", mem, size, mem + i, mem[i]);
        if (data_8074A8D0_debug) {
            break;
        }
    }
    return result;
}

bool JKRHeap::isSubHeap(JKRHeap* heap) const {
    if (!heap)
        return false;

    if (mChildTree.getNumChildren() != 0) {
        for (JSUTreeIterator<JKRHeap> iterator = mChildTree.getFirstChild(); iterator != mChildTree.getEndChild();
             ++iterator)
        {
            if (iterator.getObject() == heap) {
                return true;
            }

            if (iterator.getObject()->isSubHeap(heap)) {
                return true;
            }
        }
    }

    return false;
}

#if PLATFORM_PC
namespace {

struct JKRFallbackBlock {
    void*    ptr;
    size_t   size;
    JKRHeap* owner;
};

JKRFallbackBlock* s_fallbackBlocks = nullptr;
size_t            s_fallbackCount = 0;
size_t            s_fallbackCapacity = 0;

std::mutex& jkrFallbackMutex() {
    static std::mutex mutex;
    return mutex;
}

void jkrFallbackRegister(void* ptr, size_t size, JKRHeap* owner) {
    if (ptr == nullptr || owner == nullptr) {
        return;
    }

    std::lock_guard<std::mutex> lock(jkrFallbackMutex());

    if (s_fallbackCount == s_fallbackCapacity) {
        size_t capacity = s_fallbackCapacity != 0 ? s_fallbackCapacity * 2 : 256;
        JKRFallbackBlock* grown = (JKRFallbackBlock*)realloc(
            s_fallbackBlocks, capacity * sizeof(JKRFallbackBlock));
        if (grown == nullptr) {
            return;
        }
        s_fallbackBlocks = grown;
        s_fallbackCapacity = capacity;
    }

    s_fallbackBlocks[s_fallbackCount].ptr = ptr;
    s_fallbackBlocks[s_fallbackCount].size = size;
    s_fallbackBlocks[s_fallbackCount].owner = owner;
    s_fallbackCount++;
}

bool jkrFallbackUnregister(void* ptr) {
    std::lock_guard<std::mutex> lock(jkrFallbackMutex());

    for (size_t i = 0; i < s_fallbackCount; i++) {
        if (s_fallbackBlocks[i].ptr == ptr) {
            s_fallbackBlocks[i] = s_fallbackBlocks[s_fallbackCount - 1];
            s_fallbackCount--;
            return true;
        }
    }
    return false;
}

void jkrFallbackFree(void* ptr) {
#if _WIN32
    _aligned_free(ptr);
#else
    free(ptr);
#endif
}

}

void JKRHeap_releaseFallbackBlocks(JKRHeap* owner) {
    JKRFallbackBlock* owned = nullptr;
    size_t ownedCount = 0;

    {
        std::lock_guard<std::mutex> lock(jkrFallbackMutex());

        for (size_t i = 0; i < s_fallbackCount; i++) {
            if (s_fallbackBlocks[i].owner == owner) {
                ownedCount++;
            }
        }

        if (ownedCount == 0) {
            return;
        }

        owned = (JKRFallbackBlock*)malloc(ownedCount * sizeof(JKRFallbackBlock));
        if (owned == nullptr) {
            return;
        }

        size_t keep = 0;
        size_t take = 0;
        for (size_t i = 0; i < s_fallbackCount; i++) {
            if (s_fallbackBlocks[i].owner == owner) {
                owned[take++] = s_fallbackBlocks[i];
            } else {
                s_fallbackBlocks[keep++] = s_fallbackBlocks[i];
            }
        }
        s_fallbackCount = keep;
    }

    size_t total = 0;
    for (size_t i = 0; i < ownedCount; i++) {
        uintptr_t blockStart = (uintptr_t)owned[i].ptr;
        uintptr_t blockEnd = blockStart + owned[i].size;
        rfTextureCacheInvalidateRange(blockStart, blockEnd);
        rfDLCacheInvalidateRange((const void*)blockStart, (const void*)blockEnd);
        jkrFallbackFree(owned[i].ptr);
        total += owned[i].size;
    }
    free(owned);

}

[[nodiscard]]
static void* fallback_alloc(size_t size, size_t align, bool log=true,
                            JKRHeap* owner=nullptr) {
    if (owner == nullptr) {
        owner = JKRHeap::getCurrentHeap();
    }

    if (log) {
        static u32 count = 0;
        static size_t total = 0;
        count++;
        total += size;

        if (count <= 16 || (count & (count - 1)) == 0) {
            const char* name = "<null>";
            u32 heapSize = 0;
            u32 freeSize = 0;
            if (owner != nullptr) {
                name = owner->getName();
                heapSize = owner->getHeapSize();
                freeSize = owner->getFreeSize();
            }

            OSReport("[NEW] JKRHeap (%s) FULL! Fallback to malloc, %u allocs, %u bytes total\n",
                     name, (unsigned)count, (unsigned)total);
        }
    }

    if (align == 0) {
        align = alignof(max_align_t);
    }

    assert((align & (align - 1)) == 0 && "Alignment must be a power of two");

    void* mem = nullptr;
#if _WIN32
    // aligned_alloc() is not available on Windows.
    // NOTE: We always use _aligned_malloc(), even for allocs <= max_align_t,
    // because otherwise we can't tell in operator delete() whether a pointer needs to be freed with
    // _aligned_free() or regular free().
    mem = _aligned_malloc(size, align);
#else
    // POSIX posix_memalign requires alignment to be a multiple of sizeof(void*).
    size_t actual_align = std::max(align, sizeof(void*));
    size = ALIGN_NEXT(size, actual_align);
    if (posix_memalign(&mem, actual_align, size) != 0) {
        mem = nullptr;
    }
#endif

    if (mem == nullptr) {
        const char* ownerName = owner != nullptr ? owner->getName() : "<null>";
        OSReport("[NEW] OUT OF MEMORY: host allocation of %u bytes (align %u) failed, heap '%s' %p\n",
                 (unsigned)size, (unsigned)align, ownerName, (void*)owner);
        OSPanic(__FILE__, __LINE__, "host allocator exhausted");
    }

    jkrFallbackRegister(mem, size, owner);
    return mem;
}
#endif

#if !PLATFORM_PC
void* operator new(size_t size) {
    return JKRHeap::alloc(size, 4, NULL);
}
#else
void* operator new(size_t size JKR_HEAP_TOKEN_PARAM) noexcept {
    if (sCurrentHeap == NULL) {
        return fallback_alloc(size, 0, false);
    }
    void* mem = JKRHeap::alloc(size, 4, NULL);
    if (mem == nullptr) {
        return fallback_alloc(size, 0, true);
    }
    return mem;
}
#endif

#if !PLATFORM_PC
void* operator new(size_t size, int alignment) {
    return JKRHeap::alloc(size, alignment, NULL);
}
#else
void* operator new(size_t size JKR_HEAP_TOKEN_PARAM, int alignment) noexcept {
    void* mem = JKRHeap::alloc(size, alignment, nullptr);
    if (mem == nullptr) {
        return fallback_alloc(size, abs(alignment), true);
    }
    return mem;
}
#endif

void* operator new(size_t size JKR_HEAP_TOKEN_PARAM, JKRHeap* heap, int alignment) IF_PORT(noexcept) {
    void* mem = JKRHeap::alloc(size, alignment, heap);
#if PLATFORM_PC
    if (mem == nullptr) {
        return fallback_alloc(size, abs(alignment), true,
                              heap != nullptr ? heap : JKRHeap::getCurrentHeap());
    }
#endif
    return mem;
}

#if !PLATFORM_PC
void* operator new[](size_t size) {
    return JKRHeap::alloc(size, 4, NULL);
}
#else
void* operator new[](size_t JKR_HEAP_TOKEN_PARAM) IF_PORT(noexcept) {
    OSPanic(__FILE__, __LINE__, "Allocation should go through JKR_NEW_ARRAY instead");
    return NULL;
}
#endif

#if !PLATFORM_PC
void* operator new[](size_t size, int alignment) {
    return JKRHeap::alloc(size, alignment, NULL);
}
#else
void* operator new[](size_t JKR_HEAP_TOKEN_PARAM, int) IF_PORT(noexcept) {
    OSPanic(__FILE__, __LINE__, "Allocation should go through JKR_NEW_ARRAY instead");
    return NULL;
}
#endif

void* operator new[](size_t JKR_HEAP_TOKEN_PARAM, JKRHeap*, int) IF_PORT(noexcept) {
    OSPanic(__FILE__, __LINE__, "Allocation should go through JKR_NEW_ARRAY instead");
    return NULL;
}

#if !PLATFORM_PC
void operator delete(void* ptr) {
    JKRHeap::free(ptr, NULL);
}
#else
void operator delete(void* ptr JKR_HEAP_TOKEN_PARAM) IF_PORT(noexcept) {
    if (ptr == NULL)
        return;
    JKRHeap* heap = JKRHeap::findFromRoot(ptr);
    if (heap == NULL) {
        jkrFallbackUnregister(ptr);
#if !_WIN32
        free(ptr);
#else
        _aligned_free(ptr);
#endif
        return;
    }
    JKRHeap::free(ptr, heap);
}
#endif

#if !PLATFORM_PC
void operator delete[](void* ptr) {
    JKRHeap::free(ptr, NULL);
}
#else
void operator delete[](void* ptr JKR_HEAP_TOKEN_PARAM) IF_PORT(noexcept) {
    if (ptr == NULL)
        return;
    JKRHeap* heap = JKRHeap::findFromRoot(ptr);
    if (heap == NULL) {
        jkrFallbackUnregister(ptr);
#if !_WIN32
        free(ptr);
#else
        _aligned_free(ptr);
#endif
        return;
    }
    JKRHeap::free(ptr, heap);
}
#endif

#if PLATFORM_PC
void* operator new(size_t size) {
    return fallback_alloc(size, 0, false);
}

void* operator new[](size_t size) {
    return fallback_alloc(size, 0, false);
}

void operator delete(void* ptr) noexcept {
    ::operator delete(ptr, JKRHeapToken::Dummy);
}

void operator delete[](void* ptr) noexcept {
    ::operator delete(ptr, JKRHeapToken::Dummy);
}

void operator delete(void* ptr, size_t) noexcept {
    ::operator delete(ptr, JKRHeapToken::Dummy);
}

void operator delete[](void* ptr, size_t) noexcept {
    ::operator delete(ptr, JKRHeapToken::Dummy);
}
#endif

s32 fillcheck_dispcount = 100;
bool data_8074A8D0_debug = true;

void JKRHeap::state_register(JKRHeap::TState* p, u32 id) const {
    JUT_ASSERT(1213, p != NULL);
    JUT_ASSERT(1214, p->getHeap() == this);
}

bool JKRHeap::state_compare(const JKRHeap::TState& r1, const JKRHeap::TState& r2) const {
    JUT_ASSERT(1222, r1.getHeap() == r2.getHeap());
    return r1.getCheckCode() == r2.getCheckCode();
}

void JKRHeap::state_dump(const JKRHeap::TState& p) const {
    JUT_LOG(1246, "check-code : 0x%08x", p.getCheckCode());
    JUT_LOG(1247, "id         : 0x%08x", p.getId());
    JUT_LOG(1248, "used size  : %u", p.getUsedSize());
}

void* ARALT_AramStartAdr = (void*)(uintptr_t)0x90000000;

void* JKRHeap::getAltAramStartAdr() { return ARALT_AramStartAdr; }

s32 JKRHeap::do_changeGroupID(u8 param_0) {
    return 0;
}

u8 JKRHeap::do_getCurrentGroupId() {
    return 0;
}

#if PLATFORM_PC

// https://github.com/TwilitRealm/dusklight/blob/a775418c667f748724c24283b9bad62ebe2dc48b/src/helpers/string.cpp#L4
namespace {
void strncpyProxy(char* dst, const char* src, size_t count) {
#if _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
    strncpy(dst, src, count);
#if _MSC_VER
#pragma warning(pop)
#endif
}
} // namespace

// https://github.com/TwilitRealm/dusklight/blob/a775418c667f748724c24283b9bad62ebe2dc48b/src/helpers/string.cpp#L21
void SafeStringCopyTruncate(char* buffer, size_t bufSize, const char* src) {
    if (buffer == src) [[unlikely]] {
        OSPanic("JKRHeap.cpp", 699, "Cannot copy string to same buffer");
    }

    if (bufSize == 0) [[unlikely]] {
        OSPanic("JKRHeap.cpp", 703, "Target buffer cannot be size zero");
    }

    strncpyProxy(buffer, src, bufSize);
    buffer[bufSize - 1] = 0;
}

void JKRHeap::setCurrentHeap(JKRHeap* heap) {
    sCurrentHeap = heap;
}

JKRHeap* JKRHeap::getCurrentHeap() {
    return sCurrentHeap;
}

void JKRHeap::setName(const char* name) {
    SafeStringCopyTruncate(mName, sizeof(mName), name);
}

void JKRHeap::setNamef(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(mName, sizeof(mName), fmt, args);
    va_end(args);
}

const char* JKRHeap::getName() const {
    return mName;
}
#endif
