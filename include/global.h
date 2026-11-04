#ifndef _global_h_
#define _global_h_

#include <memory>
#include "rainfall/platform/pc.h"

#if PLATFORM_PC
#include "d/d_meter2_info.h"

static inline u8 Global_GetPauseStatus() {
    return g_meter2_info.getPauseStatus();
}
#endif

// Version ordering defined in configure.py
#ifdef PLATFORM_PC

#ifndef VERSION_GCN_USA
#define VERSION_GCN_USA          0
#endif
#ifndef VERSION_GCN_PAL
#define VERSION_GCN_PAL          1
#endif
#ifndef VERSION_GCN_JPN
#define VERSION_GCN_JPN          2
#endif
#define VERSION_WII_USA_R0       3
#define VERSION_WII_USA_R2       4
#define VERSION_WII_PAL          5
#define VERSION_WII_JPN          6
#define VERSION_WII_KOR          7
#define VERSION_WII_USA_KIOSK    8
#define VERSION_WII_PAL_KIOSK    9
#define VERSION_SHIELD           10
#define VERSION_SHIELD_PROD      11
#define VERSION_SHIELD_DEBUG     12

#undef PLATFORM_GCN
#undef PLATFORM_WII
#undef PLATFORM_SHIELD
#define PLATFORM_GCN    0
#define PLATFORM_WII    0
#define PLATFORM_SHIELD 0

#define REGION_USA (VERSION == VERSION_GCN_USA || VERSION == VERSION_WII_USA_R0 || VERSION == VERSION_WII_USA_R2 || VERSION == VERSION_WII_USA_KIOSK)
#define REGION_PAL (VERSION == VERSION_GCN_PAL || VERSION == VERSION_WII_PAL || VERSION == VERSION_WII_PAL_KIOSK)
#define REGION_JPN (VERSION == VERSION_GCN_JPN || VERSION == VERSION_WII_JPN)
#define REGION_KOR (VERSION == VERSION_WII_KOR)
#define REGION_CHN (VERSION == VERSION_SHIELD || VERSION == VERSION_SHIELD_PROD || VERSION == VERSION_SHIELD_DEBUG)

#else

#define VERSION_GCN_USA          0
#define VERSION_GCN_PAL          1
#define VERSION_GCN_JPN          2
#define VERSION_WII_USA_R0       3
#define VERSION_WII_USA_R2       4
#define VERSION_WII_PAL          5
#define VERSION_WII_JPN          6
#define VERSION_WII_KOR          7
#define VERSION_WII_USA_KIOSK    8
#define VERSION_WII_PAL_KIOSK    9
#define VERSION_SHIELD           10
#define VERSION_SHIELD_PROD      11
#define VERSION_SHIELD_DEBUG     12

#define PLATFORM_GCN    (VERSION >= VERSION_GCN_USA && VERSION <= VERSION_GCN_JPN)
#define PLATFORM_WII    (VERSION >= VERSION_WII_USA_R0 && VERSION <= VERSION_WII_PAL_KIOSK)
#define PLATFORM_SHIELD (VERSION >= VERSION_SHIELD && VERSION <= VERSION_SHIELD_DEBUG)

#define REGION_USA (VERSION == VERSION_GCN_USA || VERSION == VERSION_WII_USA_R0 || VERSION == VERSION_WII_USA_R2 || VERSION == VERSION_WII_USA_KIOSK)
#define REGION_PAL (VERSION == VERSION_GCN_PAL || VERSION == VERSION_WII_PAL || VERSION == VERSION_WII_PAL_KIOSK)
#define REGION_JPN (VERSION == VERSION_GCN_JPN || VERSION == VERSION_WII_JPN)
#define REGION_KOR (VERSION == VERSION_WII_KOR)
#define REGION_CHN (VERSION == VERSION_SHIELD || VERSION == VERSION_SHIELD_PROD || VERSION == VERSION_SHIELD_DEBUG)

#endif // PLATFORM_PC

// define DEBUG if it isn't already so it can be used in conditions
#ifndef DEBUG
#define DEBUG 0
#endif

#if TARGET_ARCHITECTURE == TARGET_64BIT || defined(PLATFORM_PC)
typedef u32 void32_t;
#else
typedef void* void32_t;
#endif

#ifdef __cplusplus
static_assert(sizeof(void32_t) == 4, "void32_t must stay 4 bytes, structs are overlaid on file data");
#endif

#define MSL_INLINE inline

#define ARRAY_SIZE(o) (s32)(sizeof(o) / sizeof(o[0]))
#define ARRAY_SIZEU(o) (sizeof(o) / sizeof(o[0]))

#if PLATFORM_PC
#define HEAP_SIZE(gcn, pc) (pc)
#else
#define HEAP_SIZE(gcn, pc) (gcn)
#endif

// Align X to the previous N bytes (N must be power of two)
#define ALIGN_PREV(X, N) ((X) & ~((N)-1))
// Align X to the next N bytes (N must be power of two)
#define ALIGN_NEXT(X, N) ALIGN_PREV(((X) + (N)-1), N)
#define IS_ALIGNED(X, N) (((X) & ((N)-1)) == 0)
#define IS_NOT_ALIGNED(X, N) (((X) & ((N)-1)) != 0)

#define ROUND(n, a) (((u32)(n) + (a)-1) & ~((a)-1))
#define TRUNC(n, a) (((u32)(n)) & ~((a)-1))

// Silence unused parameter warnings.
// Necessary for debug matches.
#define UNUSED(x) ((void)(x))

#ifdef __MWERKS__
#ifndef decltype
#define decltype __decltype__
#endif
#endif

#define _SDA_BASE_(dummy) 0
#define _SDA2_BASE_(dummy) 0

#ifdef __MWERKS__
#define GLUE(a, b) a##b
#define GLUE2(a, b) GLUE(a, b)

#if VERSION == VERSION_GCN_USA
#define STATIC_ASSERT(cond) typedef char GLUE2(static_assertion_failed, __LINE__)[(cond) ? 1 : -1]
#else
#define STATIC_ASSERT(...)
#endif
#else
#define STATIC_ASSERT(...)
#endif

#define FAST_DIV(x, n) (x >> (n / 2))

#define SQUARE(x) ((x) * (x))

#define POINTER_ADD_TYPE(type_, ptr_, offset_) ((type_)((unsigned long)(ptr_) + (unsigned long)(offset_)))
#define POINTER_ADD(ptr_, offset_) POINTER_ADD_TYPE(__typeof__(ptr_), ptr_, offset_)

// floating-point constants
static const float INF = 2000000000.0f;

// hack to make strings with no references compile properly
#define DEAD_STRING(s) OSReport(s)

#define READU32_BE(ptr, offset) \
    (((u32)ptr[offset] << 24) | ((u32)ptr[offset + 1] << 16) | ((u32)ptr[offset + 2] << 8) | (u32)ptr[offset + 3]);

#ifndef NO_INLINE
#ifdef __MWERKS__
#define NO_INLINE __attribute__((never_inline))
#else
#define NO_INLINE
#endif
#endif

// Hack to trick the compiler into not inlining functions that use this macro.
#define FORCE_DONT_INLINE \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0;

#ifdef __MWERKS__
#define SJIS(character, value) character
#else
#define SJIS(character, value) ((u32)value)
#endif

#ifdef __MWERKS__
#define ASM asm
#else
#define ASM
#endif

// potential fakematch?
#if PLATFORM_SHIELD
    #define UNSET_FLAG(var, flag, type) (var) &= (type)~(flag)
#else
    #define UNSET_FLAG(var, flag, type) (var) &= ~(flag)
#endif

// Macro for multi-character literals that exceed 4 bytes (e.g. 'ari_os').
// CW encodes all characters in big-endian order into the full integer, but GCC/Clang
// truncate multi-char constants to int (4 bytes). This macro produces matching u64
// values on all compilers. For <=4-char literals, raw constants like 'ABCD' are fine.
#ifdef __MWERKS__
    #define MULTI_CHAR(x) (x)
#else
#if __cplusplus
    template <int N>
    inline constexpr unsigned long long MultiCharLiteral(const char (&buf)[N]) {
        static_assert(N - 1 >= 3 && N - 1 <= 10, "MULTI_CHAR literal must be 1-8 characters");
        unsigned long long out = 0;
        for (int i = 1; i < N - 2; i++) {
            out = (out << 8) | static_cast<unsigned char>(buf[i]);
        }
        return out;
    }
    #define MULTI_CHAR(x) MultiCharLiteral(#x)
#endif
#endif

// potential fakematch?
#if DEBUG
#define FABSF fabsf
#else
#define FABSF std::fabs
#endif

#ifndef __MWERKS__
#if __cplusplus
#include <cmath>
using std::isnan;
#endif
#endif

// Comparing a non-volatile reference type to NULL is tautological
// and triggers a warning on modern compilers, but in some cases is
// required to match the original assembly.
#if defined(__MWERKS__) || defined(DECOMPCTX)
#define IS_REF_NULL(r) (&(r) == NULL)
#define IS_REF_NONNULL(r) (&(r) != NULL)
#else
#define IS_REF_NULL(r) (0)
#define IS_REF_NONNULL(r) (1)
#endif

// Credits to Dusklight for these convenient macros
#if PLATFORM_PC
static inline int ppcDiv(int num, int den) {
    if (den == 0) {
        return 0;
    }
    if (den == -1 && num == (-2147483647 - 1)) {
        return num;
    }
    return num / den;
}
static inline int ppcMod(int num, int den) {
    if (den == 0 || (den == -1 && num == (-2147483647 - 1))) {
        return 0;
    }
    return num % den;
}
static inline unsigned int ppcDivU(unsigned int num, unsigned int den) {
    if (den == 0u) {
        return 0u;
    }
    return num / den;
}
static inline unsigned int ppcModU(unsigned int num, unsigned int den) {
    if (den == 0u) {
        return 0u;
    }
    return num % den;
}
#define PPC_DIV(num, den) ppcDiv((num), (den))
#define PPC_MOD(num, den) ppcMod((num), (den))
#define PPC_DIVU(num, den) ppcDivU((num), (den))
#define PPC_MODU(num, den) ppcModU((num), (den))
#define IF_PORT(statement) statement
#define IF_PORT_BLOCK(cond) if (cond) {
#define IF_PORT_BLOCK_END }
#define IF_PORT_ARG(expr) , expr
#define IF_NOT_PORT(statement)
#define PORT_IF_ELSE(port, orig) port
namespace cr { namespace game {
bool IsGcn();
bool IsWii();
bool IsRegionUsa();
bool IsRegionPal();
bool IsRegionJpn();
} }
#define DISC_IS_GCN     (cr::game::IsGcn())
#define DISC_IS_WII     (cr::game::IsWii())
#define DISC_REGION_USA (cr::game::IsRegionUsa())
#define DISC_REGION_PAL (cr::game::IsRegionPal())
#define DISC_REGION_JPN (cr::game::IsRegionJpn())
#else
#define PPC_DIV(num, den) ((num) / (den))
#define PPC_MOD(num, den) ((num) % (den))
#define PPC_DIVU(num, den) ((num) / (den))
#define PPC_MODU(num, den) ((num) % (den))
#define IF_PORT(statement)
#define IF_PORT_ARG(expr)
#define IF_PORT_BLOCK(cond)
#define IF_PORT_BLOCK_END
#define IF_NOT_PORT(statement) statement
#define PORT_IF_ELSE(port, orig) orig
#define DISC_IS_GCN     PLATFORM_GCN
#define DISC_IS_WII     PLATFORM_WII
#define DISC_REGION_USA REGION_USA
#define DISC_REGION_PAL REGION_PAL
#define DISC_REGION_JPN REGION_JPN
#endif

#endif
