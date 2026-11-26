#include "cr/mod/augment_modules.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/hooks.hpp"
#include "cr/mod/lua_util.hpp"

#include <augment/augment.hpp>
#include <lua.h>
#include <lualib.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_set>

namespace cr::mod {
    namespace {
        constexpr int kMaxCallArgs = 16;
        constexpr std::size_t kArgSlotSize = 16;
        constexpr std::size_t kMaxInternedStrings = 4096;
        constexpr std::size_t kMaxInternedBytes = 256 * 1024;

        std::unordered_set<std::string> sInterned;
        std::size_t sInternedBytes = 0;

        std::string checkSymbol(lua_State *L, int index, const char *what) {
            const char *name = luaL_checkstring(L, index);
            const auto symbol = hooks::symbolOf(name);
            if (!symbol)
                luaL_error(L, "%s: unknown, ambiguous or blocked symbol '%s'", what, name);
            return *symbol;
        }

        void *argumentAddress(lua_State *L, const char *what) {
            void **tlsArgs = hooks::currentArgs();
            const int count = hooks::currentArgCount();
            const int index = luaL_checkinteger(L, 1);
            if (count > 0 && tlsArgs) {
                if (index < 0 || index >= count)
                    luaL_error(L, "%s: argument %d out of range (hook has %d)", what, index, count);
                if (!tlsArgs[index])
                    luaL_error(L, "%s: argument %d is unavailable", what, index);
                return tlsArgs[index];
            }

            AugmentCtx *ctx = hooks::currentCtx();
            if (!ctx)
                luaL_error(L, "%s called outside a hook", what);
            if (index < 0 || index >= ctx->arg_count)
                luaL_error(L, "%s: argument %d out of range (hook has %d)", what, index, ctx->arg_count);
            if (!ctx->args || !ctx->args[index])
                luaL_error(L, "%s: argument %d is unavailable", what, index);
            return ctx->args[index];
        }

        int mixinRegister(lua_State *L) {
            const char *name = luaL_checkstring(L, 1);
            const char *phaseName = luaL_checkstring(L, 2);
            luaL_checktype(L, 3, LUA_TFUNCTION);
            const int priority = luaL_optinteger(L, 4, 0);
            const char *tag = luaL_optstring(L, 5, "");

            const auto phase = hooks::parsePhase(phaseName);
            if (!phase)
                luaL_error(L, "Mixin.register: unknown phase '%s'", phaseName);

            hooks::LuaHook hook;
            hook.symbol = name;
            hook.phase = *phase;
            hook.priority = priority;
            hook.tag = tag;
            hook.fnRef = lua_ref(L, 3);

            std::string error;
            const std::string &modId = activeModId();
            const int id = hooks::add(modId, std::move(hook), error);
            if (id == 0) {
                if (modId.empty())
                    luaL_error(L, "Mixin.register: %s", error.c_str());
                lua_pushnil(L);
                lua_pushstring(L, error.c_str());
                return 2;
            }
            lua_pushinteger(L, id);
            return 1;
        }

        int mixinUnregister(lua_State *L) {
            lua_pushboolean(L, hooks::remove(luaL_checkinteger(L, 1), activeModId()));
            return 1;
        }

        int mixinArg(lua_State *L) {
            void *address = argumentAddress(L, "Mixin.arg");
            lua::pushMemory(L, lua::checkKind(L, 2), address);
            return 1;
        }

        int mixinSetArg(lua_State *L) {
            void *address = argumentAddress(L, "Mixin.set_arg");
            lua::storeArgument(L, lua::checkKind(L, 2), address, 3, hooks::currentSymbol(), luaL_checkinteger(L, 1),
                               "Mixin.set_arg");
            return 0;
        }

        int mixinResolve(lua_State *L) {
            const auto symbol = hooks::symbolOf(luaL_checkstring(L, 1));
            void *address = symbol ? augment_resolve(symbol->c_str()) : nullptr;
            if (address)
                lua_pushlightuserdata(L, address);
            else
                lua_pushnil(L);
            return 1;
        }

        int mixinCall(lua_State *L) {
            const std::string symbol = checkSymbol(L, 1, "Mixin.call");
            luaL_checktype(L, 2, LUA_TTABLE);
            luaL_checktype(L, 3, LUA_TTABLE);
            const int instance = luaL_optinteger(L, 4, -1);

            const int count = lua_objlen(L, 2);
            if (lua_objlen(L, 3) != count)
                luaL_error(L, "Mixin.call: %d kinds but %d values", count, lua_objlen(L, 3));
            if (count > kMaxCallArgs)
                luaL_error(L, "Mixin.call: at most %d arguments are supported", kMaxCallArgs);

            const AugmentArg *params = nullptr;
            const int paramCount = augment_fn_params(symbol.c_str(), &params);
            for (int i = 0; i < paramCount && params; ++i) {
                if (params[i].kind && std::string_view(params[i].kind).starts_with("struct:"))
                    luaL_error(L, "Mixin.call: '%s' takes a struct by value (parameter %d), which is not supported",
                           symbol.c_str(), i + 1);
            }
            const char *selfView = augment_fn_self_view(symbol.c_str());
            const bool member = selfView && *selfView;
            if (count != paramCount && !(member && count == paramCount + 1)) {
                if (member)
                    luaL_error(L, "Mixin.call: '%s' takes %d argument(s) or %d with an explicit self, got %d",
                           symbol.c_str(),
                           paramCount, paramCount + 1, count);
                luaL_error(L, "Mixin.call: '%s' takes %d argument(s), got %d", symbol.c_str(), paramCount, count);
            }

            const char *retKind = augment_fn_ret(symbol.c_str());
            const std::string_view retName = retKind ? retKind : "void";
            if (retName.starts_with("struct:"))
                luaL_error(L, "Mixin.call: '%s' returns a struct, which is not supported", symbol.c_str());

            alignas(16) unsigned char storage[kMaxCallArgs][kArgSlotSize] = {};
            void *argv[kMaxCallArgs] = {};
            for (int i = 0; i < count; ++i) {
                lua_rawgeti(L, 2, i + 1);
                const char *kindName = lua_tostring(L, -1);
                if (!kindName)
                    luaL_error(L, "Mixin.call: kind %d is not a string", i + 1);
                if (std::string_view(kindName).starts_with("struct:"))
                    luaL_error(L, "Mixin.call: struct argument %d is not supported", i + 1);
                const auto kind = lua::parseKind(kindName);
                if (!kind)
                    luaL_error(L, "Mixin.call: unknown kind '%s' for argument %d", kindName, i + 1);
                lua_rawgeti(L, 3, i + 1);
                lua::storeMemory(L, *kind, storage[i], -1);
                lua_pop(L, 2);
                argv[i] = storage[i];
            }

            alignas(16) unsigned char result[64] = {};
            const bool hasResult = retName != "void";
            if (!augment_call(symbol.c_str(), argv, static_cast<unsigned>(count), hasResult ? result : nullptr,
                              instance)) {
                lua_pushnil(L);
                lua_pushfstring(L, "call to '%s' failed", symbol.c_str());
                return 2;
            }

            if (!hasResult) {
                lua_pushboolean(L, 1);
                return 1;
            }
            const auto kind = lua::parseKind(retName);
            lua::pushMemory(L, kind ? *kind : lua::MemKind::I64, result);
            return 1;
        }

        int mixinCstr(lua_State *L) {
            std::size_t length = 0;
            const char *text = luaL_checklstring(L, 1, &length);
            std::string value(text, length);

            auto it = sInterned.find(value);
            if (it == sInterned.end()) {
                if (sInterned.size() >= kMaxInternedStrings || sInternedBytes + length + 1 > kMaxInternedBytes)
                    luaL_error(L, "Mixin.cstr: string pool is full");
                sInternedBytes += length + 1;
                it = sInterned.insert(std::move(value)).first;
            }
            lua_pushlightuserdata(L, const_cast<char*>(it->c_str()));
            return 1;
        }
    }

    int openAugmentMixin(lua_State *L) {
        lua_createtable(L, 0, 14);
        lua::setFunction(L, "register", mixinRegister);
        lua::setFunction(L, "unregister", mixinUnregister);
        lua::setFunction(L, "call", mixinCall);
        lua::setFunction(L, "read", lua::readMemory);
        lua::setFunction(L, "write", lua::writeMemory);
        lua::setFunction(L, "read_str", lua::readString);
        lua::setFunction(L, "write_str", lua::writeString);
        lua::setFunction(L, "readStr", lua::readString);
        lua::setFunction(L, "writeStr", lua::writeString);
        lua::setFunction(L, "arg", mixinArg);
        lua::setFunction(L, "getArg", mixinArg);
        lua::setFunction(L, "set_arg", mixinSetArg);
        lua::setFunction(L, "setArg", mixinSetArg);
        lua::setFunction(L, "resolve", mixinResolve);
        lua::setFunction(L, "cstr", mixinCstr);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
