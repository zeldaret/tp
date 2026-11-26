#include "cr/helpers/string.hpp"
#ifdef __SWITCH__
#include <fmt/format.h>
#else
#include <spdlog/fmt/fmt.h>
#endif
#include "dolphin/os.h"

// Credits to Dusklight: https://github.com/TwilitRealm/dusklight/blob/58c31d304c70effe9454aa0200c578f7ac86144f/src/helpers/string.cpp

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
}  // namespace

void TextSpan::CrashSpawnEmpty() {
    OSPanic("string.cpp", 19, "Span is empty!");
}

void SafeStringCopyTruncate(char* buffer, size_t bufSize, const char* src) {
    if (buffer == src) [[unlikely]] {
        OSPanic("string.cpp", 24, "Cannot copy string to same buffer");
    }

    if (bufSize == 0) [[unlikely]] {
        OSPanic("string.cpp", 28, "Target buffer cannot be size zero");
    }

    strncpyProxy(buffer, src, bufSize);
    buffer[bufSize - 1] = 0;
}

void SafeStringCopy(char* buffer, size_t bufSize, const char* src) {
    if (bufSize == 0) [[unlikely]] {
        OSPanic("string.cpp", 37, "Target buffer cannot be size zero");
    }

    if (buffer == src) [[unlikely]] {
        OSPanic("string.cpp", 41, "Cannot copy string to same buffer");
    }

    const auto srcSize = strlen(src);
    if (srcSize > bufSize - 1) [[unlikely]] {
        const auto msg = fmt::format(
            "Destination buffer too small! Need {}, have {}",
            srcSize + 1,
            bufSize);
        OSPanic("string.cpp", 50, msg.c_str());
    }

    strncpyProxy(buffer, src, bufSize);
    buffer[bufSize - 1] = 0;
}

void SafeStringCat(char* buffer, size_t bufSize, const char* src) {
    if (bufSize == 0) [[unlikely]] {
        OSPanic("string.cpp", 59, "Target buffer cannot be size zero");
    }

    if (buffer == src) [[unlikely]] {
        OSPanic("string.cpp", 63, "Cannot copy string to same buffer");
    }

    const auto dstSize = strnlen(buffer, bufSize);
    const auto srcSize = strlen(src);
    if (dstSize + srcSize + 1 > bufSize) [[unlikely]] {
        OSPanic("string.cpp", 69, "Destination buffer too small!");
    }

    memcpy(buffer + dstSize, src, srcSize);
    buffer[dstSize + srcSize] = 0;
}

int SafeStringVPrintf(char* buffer, size_t bufSize, const char* src, std::va_list args) {
    if (bufSize == 0) [[unlikely]] {
        OSPanic("string.cpp", 78, "Target buffer cannot be size zero");
    }

    return vsnprintf(buffer, bufSize, src, args);
}
