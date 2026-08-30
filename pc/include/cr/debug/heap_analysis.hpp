#pragma once
#ifndef HEAP_TRACKER_H
#define HEAP_TRACKER_H

#include <cstdint>
#include <cstddef>

struct AllocRecord {
    size_t      size;
    const char* tag;
    const char* file;
    int         line;
    uint32_t    serial;
};

struct HeapTagEntry {
    const char* tag;
    size_t      count;
    size_t      bytes;
};

struct HeapAllocSummary {
    void*       ptr;
    size_t      size;
    const char* tag;
    const char* file;
    int         line;
    uint32_t    serial;
};

#ifdef HEAP_ANALYSIS

struct HeapTagScope {
    explicit HeapTagScope(const char* tag) noexcept;
    ~HeapTagScope() noexcept;
    HeapTagScope(const HeapTagScope&)            = delete;
    HeapTagScope& operator=(const HeapTagScope&) = delete;
};

#define HEAP_TAG(name) HeapTagScope _heaptag_##__LINE__(name)

class HeapTracker {
public:
    static HeapTracker& get() noexcept;

    void record(void* ptr, size_t size, void* callerPc, const char* siteFile,
                int siteLine) noexcept;
    bool remove(void* ptr, bool silent = false) noexcept;
    void report() noexcept;
    static const char* currentTag() noexcept;
    void removeRange(void* base, size_t size) noexcept;

    size_t  getLiveCount() const noexcept;
    size_t  getLiveBytes() const noexcept;
    uint32_t getTotalSerial() const noexcept;
    size_t  collectTagBreakdown(HeapTagEntry* out, size_t maxEntries) const noexcept;
    size_t  collectLargestLive(HeapAllocSummary* out, size_t maxEntries) const noexcept;

private:
    HeapTracker() noexcept;
    ~HeapTracker() noexcept;

    struct Impl;
    Impl* mImpl;
};

#if defined(_MSC_VER)
#define HEAP_RETURN_ADDRESS() _ReturnAddress()
#else
#define HEAP_RETURN_ADDRESS() __builtin_return_address(0)
#endif

#define HEAP_TRACK_ALLOC(ptr, size) \
    HeapTracker::get().record((ptr), (size), HEAP_RETURN_ADDRESS(), nullptr, 0)

#define HEAP_TRACK_ALLOC_AT(ptr, size) \
    HeapTracker::get().record((ptr), (size), HEAP_RETURN_ADDRESS(), __FILE__, __LINE__)

#define HEAP_TRACK_FREE(ptr) \
    HeapTracker::get().remove(ptr)

#define HEAP_REPORT() HeapTracker::get().report()

#else

#define HEAP_TAG(name)              ((void)0)
#define HEAP_TRACK_ALLOC(ptr, size) ((void)0)
#define HEAP_TRACK_FREE(ptr)        ((void)0)
#define HEAP_REPORT()               ((void)0)

#endif // HEAP_ANALYSIS

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
void heapAnalysisDrawPanel(bool* show);
void heapAnalysisFrameTick(void);
#endif

#endif // HEAP_TRACKER_H
