#ifndef CR_MOD_LUA_UTIL_HPP
#define CR_MOD_LUA_UTIL_HPP

#include <lua.h>

#include <cstddef>
#include <optional>
#include <string_view>

namespace cr::mod::lua {
    enum class MemKind {
        U8,
        I8,
        U16,
        I16,
        U32,
        I32,
        U64,
        I64,
        F32,
        F64,
        Ptr,
        Pmf,
    };

    std::optional<MemKind> parseKind(std::string_view name);

    MemKind checkKind(lua_State *L, int index);

    void pushMemory(lua_State *L, MemKind kind, const void *address);

    void storeMemory(lua_State *L, MemKind kind, void *address, int valueIndex);

    std::size_t kindSize(MemKind kind);

    void storeArgument(lua_State *L, MemKind kind, void *address, int valueIndex, std::string_view symbol, int argIndex,
                       const char *what);

    void *checkPointer(lua_State *L, int index, const char *what);

    void *offsetPointer(lua_State *L, void *base, int offsetIndex, const char *what);

    int readMemory(lua_State *L);

    int writeMemory(lua_State *L);

    int readString(lua_State *L);

    int writeString(lua_State *L);

    lua_State *callbackThread();

    void resetCallbackThread(bool stateAlive);

    bool loadSharedModule(lua_State *L, const char *name, const unsigned char *source, unsigned int length);

    bool protectedCall(lua_State *L, int nargs, int nresults, std::string_view modId, std::string_view what);

    bool runProtected(lua_State *L, lua_CFunction fn, void *data, std::string_view modId,
                      std::string_view what) noexcept;

    void setFunction(lua_State *L, const char *name, lua_CFunction fn);
}

#endif
