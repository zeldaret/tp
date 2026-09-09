#ifdef HEAP_ANALYSIS

#include "cr/debug/heap_analysis.hpp"
#include "cr/utility/log.hpp"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <vector>

#if defined(__GNUC__) || defined(__clang__)
#include <cxxabi.h>
#endif

#if defined(__APPLE__) || (defined(__linux__) && !defined(__ANDROID__))
#include <dlfcn.h>
#include <execinfo.h>
#endif

#if defined(_MSC_VER)
#include <intrin.h>
#endif

CR_FILENAME_LOGGER();

static constexpr int kTagStackDepth = 16;

struct TagStack {
    const char* tags[kTagStackDepth] = {};
    int         depth                = 0;

    void push(const char* tag) noexcept {
        if (depth < kTagStackDepth) {
            tags[depth++] = tag;
        } else {
            LOG_WARN("[heap][tag] tag stack overflow; ignoring push of '{}'", tag);
        }
    }

    void pop() noexcept {
        if (depth > 0) --depth;
    }

    const char* top() const noexcept {
        return depth > 0 ? tags[depth - 1] : "untagged";
    }
};

static thread_local TagStack s_tagStack;

static const char* pathBasename(const char* path) noexcept {
    if (!path) {
        return "unknown";
    }
    const char* slash = strrchr(path, '/');
    const char* bslash = strrchr(path, '\\');
    if (slash && (!bslash || slash > bslash)) {
        return slash + 1;
    }
    if (bslash) {
        return bslash + 1;
    }
    return path;
}

static std::string demangleSymbol(const char* mangled) {
    if (!mangled) {
        return "?";
    }
#if defined(__GNUC__) || defined(__clang__)
    int status = 0;
    char* demangled = abi::__cxa_demangle(mangled, nullptr, nullptr, &status);
    if (demangled) {
        std::string out(demangled);
        std::free(demangled);
        return out;
    }
#endif
    return mangled;
}

static std::string shortSymbolName(const std::string& sym) {
    const size_t paren = sym.find('(');
    return (paren != std::string::npos) ? sym.substr(0, paren) : sym;
}

static bool isItaniumNewDeleteMangled(const char* sym) {
    if (!sym || sym[0] != '_' || sym[1] != 'Z') {
        return false;
    }
    if (sym[2] == 'n') {
        return true;
    }
    if (sym[2] == 'd' && (sym[3] == 'l' || sym[3] == 'a')) {
        return true;
    }
    return false;
}

static bool shouldSkipFrameSymbol(const char* sym) {
    if (!sym || !sym[0]) {
        return true;
    }
    if (isItaniumNewDeleteMangled(sym)) {
        return true;
    }
    static const char* kSkip[] = {
        "pc_alloc_raw", "pc_heap", "HeapTracker", "record", "remove",
        "calloc", "malloc", "realloc", "operator new", "operator delete",
        "JKRHeap", "JKRExpHeap", "JKRSolidHeap", "PCSolidHeap", "do_alloc",
        "mDoExt_", "heapAnalysis", "_malloc", "_calloc", "_free",
        "nanov2", "szone_malloc", "mach_vm", "std::__",
    };
    for (const char* sub : kSkip) {
        if (strstr(sym, sub)) {
            return true;
        }
    }
    return false;
}

static bool isValidRawSymbol(const char* sym) {
    if (!sym) {
        return false;
    }

    const size_t len = strnlen(sym, 512);
    if (len < 2 || len >= 512) {
        return false;
    }

    size_t ident = 0;
    for (size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(sym[i]);
        if (c < 32 || c >= 127) {
            return false;
        }
        if (c == '?' || c == '/' || c == '\\' || c == '@' || c == '%') {
            return false;
        }
        if (std::isalnum(c) || c == '_') {
            ++ident;
        } else if (!strchr(":.~<>*&()[]!+-, ", c)) {
            return false;
        }
    }

    return ident >= 2;
}

static bool isUsableCallerName(const char* name) {
    if (!name || !name[0]) {
        return false;
    }

    const size_t len = strlen(name);
    if (len < 2 || len > 160) {
        return false;
    }

    const unsigned char first = static_cast<unsigned char>(name[0]);
    if (!(std::isalpha(first) || first == '_' || first == '~')) {
        return false;
    }

    size_t ident = 0;
    for (size_t i = 0; name[i]; ++i) {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        if (c < 32 || c >= 127 || c == '?' || c == '/' || c == '\\') {
            return false;
        }
        if (std::isalnum(c) || c == '_') {
            ++ident;
        } else if (!strchr(":.~<>*&()[]!+-, ", c)) {
            return false;
        }
    }

    return ident >= 2;
}

HeapTagScope::HeapTagScope(const char* tag) noexcept { s_tagStack.push(tag); }
HeapTagScope::~HeapTagScope() noexcept               { s_tagStack.pop();     }

template <typename T>
struct RawAllocator {
    using value_type = T;
    RawAllocator() noexcept = default;
    template <typename U> RawAllocator(const RawAllocator<U>&) noexcept {}
    T*   allocate(std::size_t n) { return static_cast<T*>(::malloc(n * sizeof(T))); }
    void deallocate(T* p, std::size_t) noexcept { ::free(p); }
    bool operator==(const RawAllocator&) const noexcept { return true; }
    bool operator!=(const RawAllocator&) const noexcept { return false; }
};

using RecordMap = std::unordered_map<
    void*,
    AllocRecord,
    std::hash<void*>,
    std::equal_to<void*>,
    RawAllocator<std::pair<void* const, AllocRecord>>
>;

struct HeapTracker::Impl {
    struct InternNode {
        char*       str  = nullptr;
        InternNode* next = nullptr;
    };

    RecordMap              map;
    std::mutex             mtx;
    std::atomic<uint32_t>  serial { 0 };
    InternNode*            internHead = nullptr;

    static thread_local bool s_reentrant;

    ~Impl() {
        for (InternNode* node = internHead; node; ) {
            InternNode* const next = node->next;
            ::free(node->str);
            ::free(node);
            node = next;
        }
    }

    // Use libc malloc so intern does not recurse through hooked operator new.
    const char* intern(std::string s) {
        auto* node = static_cast<InternNode*>(::malloc(sizeof(InternNode)));
        if (!node) {
            return "unknown";
        }
        const size_t len = s.size();
        node->str = static_cast<char*>(::malloc(len + 1));
        if (!node->str) {
            ::free(node);
            return "unknown";
        }
        std::memcpy(node->str, s.c_str(), len + 1);
        node->next = internHead;
        internHead = node;
        return node->str;
    }
};

thread_local bool HeapTracker::Impl::s_reentrant = false;

HeapTracker::HeapTracker() noexcept
    : mImpl(new (::malloc(sizeof(Impl))) Impl()) {}

HeapTracker::~HeapTracker() noexcept {
    if (mImpl) {
        mImpl->~Impl();
        ::free(mImpl);
    }
}

HeapTracker& HeapTracker::get() noexcept {
    static HeapTracker* s_instance = []() -> HeapTracker* {
        void* mem = ::malloc(sizeof(HeapTracker));
        return new (mem) HeapTracker();
    }();
    return *s_instance;
}

const char* HeapTracker::currentTag() noexcept {
    return s_tagStack.top();
}

void HeapTracker::record(void* ptr, size_t size, void* callerPc, const char* siteFile,
                         int siteLine) noexcept {
    if (!ptr || !mImpl) return;
    if (mImpl->s_reentrant) return;

    const char* scopeTag = s_tagStack.top();
    const bool hasScope = scopeTag && strcmp(scopeTag, "untagged") != 0;

    const char* tag = "unknown";
    const char* source = "unknown";
    int line = 0;

    mImpl->s_reentrant = true;
    {
        std::lock_guard<std::mutex> lock(mImpl->mtx);

        if (hasScope) {
            tag = mImpl->intern(scopeTag);
            source = tag;
        } else if (siteFile && siteLine > 0) {
            tag = mImpl->intern(pathBasename(siteFile));
            source = tag;
            line = siteLine;
        } else {
#if defined(__APPLE__) || (defined(__linux__) && !defined(__ANDROID__))
            void* frames[32] = {};
            const int frameCount = backtrace(frames, 32);
            int start = 1;
            if (callerPc) {
                for (int i = 0; i < frameCount; ++i) {
                    if (frames[i] == callerPc) {
                        start = i + 1;
                        break;
                    }
                }
            }
            for (int i = start; i < frameCount; ++i) {
                Dl_info info = {};
                if (!dladdr(frames[i], &info) || !info.dli_sname) {
                    continue;
                }
                if (!isValidRawSymbol(info.dli_sname)) {
                    continue;
                }
                const std::string demangled = demangleSymbol(info.dli_sname);
                const std::string shortName = shortSymbolName(demangled);
                if (shouldSkipFrameSymbol(info.dli_sname) ||
                    shouldSkipFrameSymbol(demangled.c_str()) ||
                    shouldSkipFrameSymbol(shortName.c_str())) {
                    continue;
                }
                if (!isUsableCallerName(shortName.c_str())) {
                    continue;
                }
                tag = mImpl->intern(shortName);
                source = tag;
                break;
            }
            if (!isUsableCallerName(tag)) {
                tag = mImpl->intern("unresolved");
                source = tag;
            }
#else
            (void)callerPc;
            tag = "unknown";
            source = "unknown";
#endif
        }

        const uint32_t serial = mImpl->serial.fetch_add(1, std::memory_order_relaxed);
        AllocRecord rec { size, tag, source, line, serial };
        mImpl->map.emplace(ptr, rec);
    }
    mImpl->s_reentrant = false;

    LOG_INFO("[heap][track_alloc] ptr={} size={:#x} caller='{}' line={} serial={}",
             ptr, size, tag, line, mImpl->serial.load() - 1);
}

bool HeapTracker::remove(void* ptr, bool silent) noexcept {
    if (!ptr || !mImpl) return true;
    if (mImpl->s_reentrant) return true;

    mImpl->s_reentrant = true;
    bool found = false;
    {
        std::lock_guard<std::mutex> lock(mImpl->mtx);
        found = mImpl->map.erase(ptr) > 0;
    }
    mImpl->s_reentrant = false;

    if (!silent) {
        if (!found) {
            LOG_WARN("[heap][track_free] ptr={}; not in tracker (double-free or untracked alloc?)", ptr);
        } else {
            LOG_INFO("[heap][track_free] ptr={}", ptr);
        }
    }
    return found;
}

void HeapTracker::removeRange(void* base, size_t bytes) noexcept {
    if (!base || !bytes || !mImpl) return;
    if (mImpl->s_reentrant) return;

    const uint8_t* lo = static_cast<uint8_t*>(base);
    const uint8_t* hi = lo + bytes;

    mImpl->s_reentrant = true;
    uint32_t evicted = 0;
    {
        std::lock_guard<std::mutex> lock(mImpl->mtx);
        for (auto it = mImpl->map.begin(); it != mImpl->map.end(); ) {
            const uint8_t* p = static_cast<uint8_t*>(it->first);
            if (p >= lo && p < hi) {
                it = mImpl->map.erase(it);
                ++evicted;
            } else {
                ++it;
            }
        }
    }
    mImpl->s_reentrant = false;

    LOG_INFO("[heap][track_range_free] base={} size={:#x} evicted={}",
             base, bytes, evicted);
}

void HeapTracker::report() noexcept {
    if (!mImpl) return;
    if (mImpl->s_reentrant) return;

    struct Entry { void* ptr; AllocRecord rec; };
    Entry* entries = nullptr;
    size_t n = 0;

    {
        std::lock_guard<std::mutex> lock(mImpl->mtx);
        if (mImpl->map.empty()) {
            LOG_INFO("[heap][report] no live allocations; clean shutdown");
            return;
        }
        LOG_WARN("[heap][report] {} live allocation(s) at shutdown:", mImpl->map.size());

        entries = static_cast<Entry*>(::malloc(mImpl->map.size() * sizeof(Entry)));
        if (!entries) {
            for (auto& [ptr, rec] : mImpl->map)
                LOG_WARN("[heap][leak] ptr={} size={:#x} tag='{}' serial={} ({}:{})",
                    ptr, rec.size, rec.tag, rec.serial, rec.file, rec.line);
            return;
        }
        for (auto& [ptr, rec] : mImpl->map)
            entries[n++] = { ptr, rec };
    }

    mImpl->s_reentrant = true;
    std::stable_sort(entries, entries + n, [](const Entry& a, const Entry& b) {
        return a.rec.serial < b.rec.serial;
    });
    mImpl->s_reentrant = false;

    for (size_t i = 0; i < n; ++i) {
        auto& e = entries[i];
        LOG_WARN("[heap][leak] ptr={} size={:#x} tag='{}' serial={} ({}:{})",
            e.ptr, e.rec.size, e.rec.tag, e.rec.serial, e.rec.file, e.rec.line);
    }
    ::free(entries);
}

size_t HeapTracker::getLiveCount() const noexcept {
    if (!mImpl) return 0;
    std::lock_guard<std::mutex> lock(mImpl->mtx);
    return mImpl->map.size();
}

size_t HeapTracker::getLiveBytes() const noexcept {
    if (!mImpl) return 0;
    std::lock_guard<std::mutex> lock(mImpl->mtx);
    size_t total = 0;
    for (const auto& [ptr, rec] : mImpl->map) {
        (void)ptr;
        total += rec.size;
    }
    return total;
}

uint32_t HeapTracker::getTotalSerial() const noexcept {
    if (!mImpl) return 0;
    return mImpl->serial.load(std::memory_order_relaxed);
}

size_t HeapTracker::collectTagBreakdown(HeapTagEntry* out, size_t maxEntries) const noexcept {
    if (!mImpl || !out || maxEntries == 0) return 0;

    struct Agg { const char* tag; size_t count; size_t bytes; };
    Agg aggs[64] = {};
    size_t aggCount = 0;

    auto findOrAdd = [&](const char* tag) -> Agg& {
        for (size_t i = 0; i < aggCount; ++i) {
            if (aggs[i].tag == tag || (tag && aggs[i].tag && strcmp(aggs[i].tag, tag) == 0))
                return aggs[i];
        }
        if (aggCount >= 64) {
            static Agg s_overflow { "other", 0, 0 };
            return s_overflow;
        }
        Agg& a = aggs[aggCount++];
        a.tag = tag ? tag : "untagged";
        a.count = 0;
        a.bytes = 0;
        return a;
    };

    static const char kUnresolved[] = "unresolved";

    {
        std::lock_guard<std::mutex> lock(mImpl->mtx);
        for (const auto& [ptr, rec] : mImpl->map) {
            (void)ptr;
            const char* bucket =
                (rec.tag && isUsableCallerName(rec.tag)) ? rec.tag : kUnresolved;
            Agg& a = findOrAdd(bucket);
            ++a.count;
            a.bytes += rec.size;
        }
    }

    mImpl->s_reentrant = true;
    std::stable_sort(aggs, aggs + aggCount, [](const Agg& a, const Agg& b) {
        return a.bytes > b.bytes;
    });
    mImpl->s_reentrant = false;

    const size_t n = (aggCount < maxEntries) ? aggCount : maxEntries;
    for (size_t i = 0; i < n; ++i) {
        out[i].tag   = aggs[i].tag;
        out[i].count = aggs[i].count;
        out[i].bytes = aggs[i].bytes;
    }
    return n;
}

size_t HeapTracker::collectLargestLive(HeapAllocSummary* out, size_t maxEntries) const noexcept {
    if (!mImpl || !out || maxEntries == 0) return 0;

    std::lock_guard<std::mutex> lock(mImpl->mtx);
    const size_t n = mImpl->map.size();
    if (n == 0) return 0;

    HeapAllocSummary* entries =
        static_cast<HeapAllocSummary*>(::malloc(n * sizeof(HeapAllocSummary)));
    if (!entries) return 0;

    static const char kUnresolved[] = "unresolved";

    size_t i = 0;
    for (const auto& [ptr, rec] : mImpl->map) {
        entries[i].ptr = ptr;
        entries[i].size = rec.size;
        entries[i].tag =
            (rec.tag && isUsableCallerName(rec.tag)) ? rec.tag : kUnresolved;
        entries[i].file =
            (rec.file && isUsableCallerName(rec.file)) ? rec.file : kUnresolved;
        entries[i].line = rec.line;
        entries[i].serial = rec.serial;
        ++i;
    }

    const size_t pick = (n < maxEntries) ? n : maxEntries;
    std::partial_sort(entries, entries + pick, entries + n,
                      [](const HeapAllocSummary& a, const HeapAllocSummary& b) {
                          return a.size > b.size;
                      });

    for (size_t j = 0; j < pick; ++j) {
        out[j] = entries[j];
    }

    ::free(entries);
    return pick;
}

#endif // HEAP_ANALYSIS
