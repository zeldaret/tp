#pragma once

#ifndef CR_ENDIAN_H
#define CR_ENDIAN_H

#include <cstdint>
#include <cstring>

#if defined(_MSC_VER)
#include <cstdlib>
#define CR_BSWAP16(x) _byteswap_ushort(x)
#define CR_BSWAP32(x) _byteswap_ulong(x)
#define CR_BSWAP64(x) _byteswap_uint64(x)
#else
#define CR_BSWAP16(x) __builtin_bswap16(x)
#define CR_BSWAP32(x) __builtin_bswap32(x)
#define CR_BSWAP64(x) __builtin_bswap64(x)
#endif

namespace cr {
    namespace utility {
        inline void swapBytes16(void *i_data, int i_count) {
            std::uint8_t *p = static_cast<std::uint8_t *>(i_data);
            for (int i = 0; i < i_count; i++) {
                std::uint16_t v;
                std::memcpy(&v, p, sizeof(v));
                v = CR_BSWAP16(v);
                std::memcpy(p, &v, sizeof(v));
                p += sizeof(v);
            }
        }

        inline void swapBytes32(void *i_data, int i_count) {
            std::uint8_t *p = static_cast<std::uint8_t *>(i_data);
            for (int i = 0; i < i_count; i++) {
                std::uint32_t v;
                std::memcpy(&v, p, sizeof(v));
                v = CR_BSWAP32(v);
                std::memcpy(p, &v, sizeof(v));
                p += sizeof(v);
            }
        }

        inline void swapBytes64(void *i_data, int i_count) {
            std::uint8_t *p = static_cast<std::uint8_t *>(i_data);
            for (int i = 0; i < i_count; i++) {
                std::uint64_t v;
                std::memcpy(&v, p, sizeof(v));
                v = CR_BSWAP64(v);
                std::memcpy(p, &v, sizeof(v));
                p += sizeof(v);
            }
        }
    }
}

#endif
