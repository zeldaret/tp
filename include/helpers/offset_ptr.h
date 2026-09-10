#ifndef HELPERS_OFFSET_PTR_H
#define HELPERS_OFFSET_PTR_H

#include <dolphin/types.h>
#include <cstdint>
#include <cstddef>

#if PLATFORM_PC
// Self-relative 4-byte pointer for GameCube binary structs on 64-bit hosts.
// Top bit (0x80000000) marks "already relocated". Bit 30 distinguishes a true
// negative self-relative offset from a positive one with the relocated flag set.
// Effective range is still ~1GB in each direction.
struct OffsetPtr {
    s32 value;

    bool isRelocated() const { return (value & 0x80000000) != 0; }

    bool setBase(void* base) {
        if (isRelocated()) {
            return false;
        }

        // value == 0 is a valid file offset (e.g. path points at the start of
        // the PPNT/RPPN array). Only unrehosted zeros mean "null" in get().
        intptr_t diff = (u8*)this - (u8*)base;
        intptr_t newDiff = (intptr_t)value - diff;
        // Relocated flag steals the sign bit; keep magnitudes in range.
        if (newDiff < -0x40000000 || newDiff > 0x7FFFFFFF) {
            return false;
        }

        value = (s32)newDiff | 0x80000000;
        return true;
    }

    void* get() const {
        if (value == 0) {
            return nullptr;
        }
        s32 realOffset = (value & 0x40000000) ? value : (value & 0x7FFFFFFF);
        return (void*)((u8*)this + realOffset);
    }

    bool operator==(void* other) const { return get() == other; }
    bool operator!=(void* other) const { return get() != other; }
    bool operator==(const OffsetPtr& other) const { return get() == other.get(); }
    bool operator!=(const OffsetPtr& other) const { return get() != other.get(); }
    explicit operator bool() const { return get() != nullptr; }
    // Keep integer conversions explicit so ptr+n prefers operator T*()
    // over built-in integer arithmetic (avoids overload ambiguity).
    explicit operator uintptr_t() const { return (uintptr_t)get(); }
    explicit operator intptr_t() const { return (intptr_t)get(); }
};

template <typename T>
struct OffsetPtrT : public OffsetPtr {
    bool setBase(void* base) { return OffsetPtr::setBase(base); }
    bool isRelocated() const { return OffsetPtr::isRelocated(); }

    T* operator->() const { return (T*)get(); }
    T& operator*() const { return *(T*)get(); }
    operator T*() const { return (T*)get(); }
    T& operator[](int index) const { return ((T*)get())[index]; }
    T* get() const { return (T*)OffsetPtr::get(); }

    template <typename TOther>
    explicit operator TOther*() const { return (TOther*)get(); }
};

template <>
struct OffsetPtrT<void> : public OffsetPtr {
    bool setBase(void* base) { return OffsetPtr::setBase(base); }
    bool isRelocated() const { return OffsetPtr::isRelocated(); }

    template <typename T>
    operator T*() const { return (T*)get(); }
    void* get() const { return OffsetPtr::get(); }
};

template <>
struct OffsetPtrT<const void> : public OffsetPtr {
    bool setBase(void* base) { return OffsetPtr::setBase(base); }
    bool isRelocated() const { return OffsetPtr::isRelocated(); }

    template <typename T>
    operator const T*() const { return (const T*)get(); }
    const void* get() const { return OffsetPtr::get(); }
};

#define OFFSET_PTR(T) OffsetPtrT<T>
#else
#define OFFSET_PTR(T) T*
#endif

#endif /* HELPERS_OFFSET_PTR_H */
