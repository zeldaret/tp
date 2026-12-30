#include "cr/mod/lua_util.hpp"

#include "cr/mod/running_mod.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <augment/augment.hpp>
#include <lualib.h>
#include <petrichor/luau.h>
#include <petrichor/petrichor.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <exception>
#include <string>
#include <unordered_map>

namespace cr::mod::lua {
    namespace {
        constexpr std::uintptr_t kMinAddress = 0x10000;
        constexpr std::uintptr_t kMaxAddress = 0x00007FFFFFFFFFFFull;
        constexpr int kMaxStringLength = 1 << 20;
        constexpr int kRepeatLimit = 3;
        constexpr std::size_t kRepeatTableLimit = 512;

        struct KindName {
            const char *name;
            MemKind kind;
        };

        constexpr KindName kKindNames[] = {
            {"u8", MemKind::U8}, {"i8", MemKind::I8}, {"s8", MemKind::I8}, {"u16", MemKind::U16},
            {"i16", MemKind::I16}, {"s16", MemKind::I16}, {"u32", MemKind::U32}, {"i32", MemKind::I32},
            {"s32", MemKind::I32}, {"u64", MemKind::U64}, {"i64", MemKind::I64}, {"s64", MemKind::I64},
            {"f32", MemKind::F32}, {"f64", MemKind::F64}, {"ptr", MemKind::Ptr}, {"pmf", MemKind::Pmf},
            {"bool", MemKind::U8},
        };

        lua_State *sThreadOwner = nullptr;
        lua_State *sThread = nullptr;
        int sThreadRef = LUA_NOREF;

        std::unordered_map<std::string, int> sRepeatCounts;

        bool validAddress(const void *address) {
            const auto value = reinterpret_cast<std::uintptr_t>(address);
            return value >= kMinAddress && value <= kMaxAddress;
        }

        std::int64_t checkInteger(lua_State *L, int index, bool unsignedWide) {
            if (lua_isboolean(L, index))
                return lua_toboolean(L, index) ? 1 : 0;
            const double value = luaL_checknumber(L, index);
            constexpr double kSignedLimit = 9223372036854775808.0;
            constexpr double kUnsignedLimit = 18446744073709551616.0;
            if (std::isnan(value) || value < -kSignedLimit || value >= (unsignedWide ? kUnsignedLimit : kSignedLimit))
                luaL_error(L, "integer value %g is out of range", value);
            if (value >= kSignedLimit)
                return static_cast<std::int64_t>(static_cast<std::uint64_t>(value));
            return static_cast<std::int64_t>(value);
        }

        int messageHandler(lua_State *L) {
            const char *message = lua_tostring(L, 1);
            if (!message)
                message = luaL_tolstring(L, 1, nullptr);
            luaL_traceback(L, L, message, 1);
            return 1;
        }

        void logFailure(std::string_view modId, std::string_view what, std::string_view message) {
            const std::string_view firstLine = message.substr(0, message.find('\n'));
            std::string key;
            key.reserve(modId.size() + what.size() + firstLine.size() + 2);
            key.append(modId).push_back('\x1f');
            key.append(what).push_back('\x1f');
            key.append(firstLine);

            if (sRepeatCounts.size() >= kRepeatTableLimit && !sRepeatCounts.contains(key))
                sRepeatCounts.clear();

            const int count = ++sRepeatCounts[key];
            const std::string_view owner = modId.empty() ? std::string_view("<no mod>") : modId;
            if (count < kRepeatLimit)
                LOG_ERROR("{}: {} failed: {}", owner, what, message);
            else if (count == kRepeatLimit)
                LOG_ERROR("{}: {} failed: {} (further identical errors suppressed)", owner, what, message);
        }
    }

    std::optional<MemKind> parseKind(std::string_view name) {
        for (const KindName &entry: kKindNames) {
            if (name == entry.name)
                return entry.kind;
        }
        return std::nullopt;
    }

    MemKind checkKind(lua_State *L, int index) {
        const char *name = luaL_checkstring(L, index);
        const auto kind = parseKind(name);
        if (!kind)
            luaL_error(L, "unknown memory kind '%s'", name);
        return *kind;
    }

    void pushMemory(lua_State *L, MemKind kind, const void *address) {
        switch (kind) {
            case MemKind::U8:
                lua_pushnumber(L, *static_cast<const std::uint8_t *>(address));
                break;
            case MemKind::I8:
                lua_pushnumber(L, *static_cast<const std::int8_t *>(address));
                break;
            case MemKind::U16:
                lua_pushnumber(L, *static_cast<const std::uint16_t *>(address));
                break;
            case MemKind::I16:
                lua_pushnumber(L, *static_cast<const std::int16_t *>(address));
                break;
            case MemKind::U32:
                lua_pushnumber(L, *static_cast<const std::uint32_t *>(address));
                break;
            case MemKind::I32:
                lua_pushnumber(L, *static_cast<const std::int32_t *>(address));
                break;
            case MemKind::U64:
                lua_pushnumber(L, static_cast<double>(*static_cast<const std::uint64_t *>(address)));
                break;
            case MemKind::I64:
                lua_pushnumber(L, static_cast<double>(*static_cast<const std::int64_t *>(address)));
                break;
            case MemKind::F32:
                lua_pushnumber(L, *static_cast<const float *>(address));
                break;
            case MemKind::F64:
                lua_pushnumber(L, *static_cast<const double *>(address));
                break;
            case MemKind::Ptr:
            case MemKind::Pmf:
                lua_pushlightuserdata(L, *static_cast<void* const*>(address));
                break;
        }
    }

    void storeMemory(lua_State *L, MemKind kind, void *address, int valueIndex) {
        switch (kind) {
            case MemKind::Ptr:
            case MemKind::Pmf: {
                if (!lua_isnil(L, valueIndex) && !lua_islightuserdata(L, valueIndex))
                    luaL_error(L, "expected a pointer (lightuserdata or nil), got %s", luaL_typename(L, valueIndex));
                void *value = lua_tolightuserdata(L, valueIndex);
                std::memcpy(address, &value, sizeof(value));
#if !defined(_MSC_VER)
                if (kind == MemKind::Pmf)
                    std::memset(static_cast<char *>(address) + sizeof(void *), 0, sizeof(void *));
#endif
                break;
            }
            case MemKind::F32: {
                const float value = static_cast<float>(luaL_checknumber(L, valueIndex));
                std::memcpy(address, &value, sizeof(value));
                break;
            }
            case MemKind::F64: {
                const double value = luaL_checknumber(L, valueIndex);
                std::memcpy(address, &value, sizeof(value));
                break;
            }
            default: {
                const std::int64_t value = checkInteger(L, valueIndex, kind == MemKind::U64);
                switch (kind) {
                    case MemKind::U8:
                    case MemKind::I8: {
                        const auto narrow = static_cast<std::uint8_t>(value);
                        std::memcpy(address, &narrow, sizeof(narrow));
                        break;
                    }
                    case MemKind::U16:
                    case MemKind::I16: {
                        const auto narrow = static_cast<std::uint16_t>(value);
                        std::memcpy(address, &narrow, sizeof(narrow));
                        break;
                    }
                    case MemKind::U32:
                    case MemKind::I32: {
                        const auto narrow = static_cast<std::uint32_t>(value);
                        std::memcpy(address, &narrow, sizeof(narrow));
                        break;
                    }
                    default:
                        std::memcpy(address, &value, sizeof(value));
                        break;
                }
                break;
            }
        }
    }

    std::size_t kindSize(MemKind kind) {
        switch (kind) {
            case MemKind::U8:
            case MemKind::I8:
                return 1;
            case MemKind::U16:
            case MemKind::I16:
                return 2;
            case MemKind::U32:
            case MemKind::I32:
            case MemKind::F32:
                return 4;
            case MemKind::Pmf:
#if defined(_MSC_VER)
                return sizeof(void *);
#else
                return 2 * sizeof(void *);
#endif
            case MemKind::U64:
            case MemKind::I64:
            case MemKind::F64:
            case MemKind::Ptr:
            default:
                return 8;
        }
    }

    void storeArgument(lua_State *L, MemKind kind, void *address, int valueIndex, std::string_view symbol, int argIndex,
                       const char *what) {
        std::optional<MemKind> declared;
        std::string declaredName;
        if (!symbol.empty()) {
            const std::string mangled(symbol);
            const AugmentArg *params = nullptr;
            const int count = augment_fn_params(mangled.c_str(), &params);
            if (params && argIndex >= 0 && argIndex < count && params[argIndex].kind) {
                declaredName = params[argIndex].kind;
                declared = parseKind(declaredName);
            }
        }
        if (declared) {
            if (kindSize(kind) > kindSize(*declared))
                luaL_error(L, "%s: argument %d is declared %s, a %d byte value does not fit", what, argIndex,
                       declaredName.c_str(), static_cast<int>(kindSize(kind)));
        } else if (kindSize(kind) > sizeof(void *)) {
            luaL_error(L, "%s: argument %d has no known type, refusing a %d byte write", what, argIndex,
                       static_cast<int>(kindSize(kind)));
        }
        storeMemory(L, kind, address, valueIndex);
    }

    void *checkPointer(lua_State *L, int index, const char *what) {
        if (!lua_islightuserdata(L, index))
            luaL_error(L, "%s: expected a pointer, got %s", what, luaL_typename(L, index));
        void *pointer = lua_tolightuserdata(L, index);
        if (!validAddress(pointer))
            luaL_error(L, "%s: invalid pointer %p", what, pointer);
        return pointer;
    }

    void *offsetPointer(lua_State *L, void *base, int offsetIndex, const char *what) {
        const std::int64_t offset = luaL_checkinteger(L, offsetIndex);
        const auto baseValue = reinterpret_cast<std::uintptr_t>(base);
        const auto magnitude = static_cast<std::uintptr_t>(offset < 0 ? -offset : offset);
        const bool inRange = validAddress(base) &&
                             (offset < 0 ? magnitude <= baseValue - kMinAddress : magnitude <= kMaxAddress - baseValue);
        if (!inRange)
            luaL_error(L, "%s: invalid address (base %p, offset %lld)", what, base, static_cast<long long>(offset));
        return reinterpret_cast<void *>(offset < 0 ? baseValue - magnitude : baseValue + magnitude);
    }

    int readMemory(lua_State *L) {
        void *base = checkPointer(L, 1, "read");
        void *address = offsetPointer(L, base, 2, "read");
        pushMemory(L, checkKind(L, 3), address);
        return 1;
    }

    int writeMemory(lua_State *L) {
        void *base = checkPointer(L, 1, "write");
        void *address = offsetPointer(L, base, 2, "write");
        storeMemory(L, checkKind(L, 3), address, 4);
        return 0;
    }

    int readString(lua_State *L) {
        void *base = checkPointer(L, 1, "readStr");
        const char *address = static_cast<const char *>(offsetPointer(L, base, 2, "readStr"));
        const int limit = luaL_checkinteger(L, 3);
        if (limit < 0 || limit > kMaxStringLength)
            luaL_error(L, "readStr: length %d out of range", limit);
        int length = 0;
        while (length < limit && address[length])
            ++length;
        lua_pushlstring(L, address, static_cast<std::size_t>(length));
        return 1;
    }

    int writeString(lua_State *L) {
        void *base = checkPointer(L, 1, "writeStr");
        char *address = static_cast<char *>(offsetPointer(L, base, 2, "writeStr"));
        const int capacity = luaL_checkinteger(L, 3);
        if (capacity < 1 || capacity > kMaxStringLength)
            luaL_error(L, "writeStr: capacity %d out of range", capacity);
        std::size_t length = 0;
        const char *text = luaL_checklstring(L, 4, &length);
        const std::size_t count = std::min<std::size_t>(length, static_cast<std::size_t>(capacity - 1));
        std::memcpy(address, text, count);
        address[count] = '\0';
        return 0;
    }

    lua_State *callbackThread() {
        lua_State *main = petrichor::lua_state();
        if (!main)
            return nullptr;
        if (sThread && sThreadOwner == main)
            return sThread;

        const int top = lua_gettop(main);
        try {
            lua_State *thread = lua_newthread(main);
            const int ref = lua_ref(main, -1);
            lua_settop(main, top);
            sThread = thread;
            sThreadRef = ref;
            sThreadOwner = main;
            return sThread;
        } catch (const std::exception &e) {
            lua_settop(main, top);
            LOG_ERROR("could not create the mod callback thread: {}", e.what());
            return nullptr;
        }
    }

    void resetCallbackThread(bool stateAlive) {
        if (stateAlive && sThreadOwner && sThreadOwner == petrichor::lua_state() && sThreadRef != LUA_NOREF)
            lua_unref(sThreadOwner, sThreadRef);
        sThread = nullptr;
        sThreadOwner = nullptr;
        sThreadRef = LUA_NOREF;
        sRepeatCounts.clear();
    }

    bool loadSharedModule(lua_State *L, const char *name, const unsigned char *source, unsigned int length) {
        lua_State *T = callbackThread();
        if (!T)
            return false;
        const int top = lua_gettop(T);
        if (!petrichor::luau_load_module(T, name, source, length)) {
            lua_settop(T, top);
            return false;
        }
        lua_xmove(T, L, 1);
        return true;
    }

    bool protectedCall(lua_State *L, int nargs, int nresults, std::string_view modId, std::string_view what) {
        running::RunScope running(modId);
        const int handlerIndex = lua_gettop(L) - nargs;
        lua_pushcfunction(L, messageHandler, "messageHandler");
        lua_insert(L, handlerIndex);

        const int status = lua_pcall(L, nargs, nresults, handlerIndex);
        if (status == LUA_OK) {
            lua_remove(L, handlerIndex);
            return true;
        }

        std::size_t length = 0;
        const char *message = lua_tolstring(L, -1, &length);
        logFailure(modId, what, message ? std::string_view(message, length) : std::string_view("unknown error"));
        lua_pop(L, 1);
        lua_remove(L, handlerIndex);
        return false;
    }

    bool runProtected(lua_State *L, lua_CFunction fn, void *data, std::string_view modId,
                      std::string_view what) noexcept {
        if (!L)
            return false;
        const int top = lua_gettop(L);
        try {
            const int status = lua_cpcall(L, fn, data);
            if (status != LUA_OK) {
                std::size_t length = 0;
                const char *message = lua_type(L, -1) == LUA_TSTRING ? lua_tolstring(L, -1, &length) : nullptr;
                logFailure(modId, what,
                           message ? std::string_view(message, length) : std::string_view("unknown error"));
            }
            lua_settop(L, top);
            return status == LUA_OK;
        } catch (const std::exception &e) {
            lua_settop(L, top);
            LOG_ERROR("{}: {} failed: {}", modId.empty() ? std::string_view("<no mod>") : modId, what, e.what());
        } catch (...) {
            lua_settop(L, top);
            LOG_ERROR("{}: {} failed with an unknown exception", modId.empty() ? std::string_view("<no mod>") : modId,
                      what);
        }
        return false;
    }

    void setFunction(lua_State *L, const char *name, lua_CFunction fn) {
        lua_pushcfunction(L, fn, name);
        lua_setfield(L, -2, name);
    }
}
