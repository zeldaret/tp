#include "cr/mod/augment_modules.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/hooks.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/timers.hpp"

#include <augment/augment.hpp>
#include <lua.h>
#include <lualib.h>
#include <petrichor/petrichor.h>

#include "prelude_augment_hook_inc.h"

#include <string>

namespace cr::mod {
    namespace {
        AugmentCtx *requireHookContext(lua_State *L, const char *what) {
            AugmentCtx *ctx = hooks::currentCtx();
            if (!ctx)
                luaL_error(L, "%s called outside a hook", what);
            return ctx;
        }

        void *argumentAddress(lua_State *L, int indexArg, const char *what) {
            AugmentCtx *ctx = requireHookContext(L, what);
            const int index = luaL_checkinteger(L, indexArg);
            if (index < 0 || index >= ctx->arg_count)
                luaL_error(L, "%s: argument %d out of range (hook has %d)", what, index, ctx->arg_count);
            if (!ctx->args || !ctx->args[index])
                luaL_error(L, "%s: argument %d is unavailable", what, index);
            return ctx->args[index];
        }

        int nativeArg(lua_State *L) {
            void *address = argumentAddress(L, 1, "Native.arg");
            lua::pushMemory(L, lua::checkKind(L, 2), address);
            return 1;
        }

        int nativeSetArg(lua_State *L) {
            void *address = argumentAddress(L, 1, "Native.setArg");
            lua::storeArgument(L, lua::checkKind(L, 2), address, 3, hooks::currentSymbol(), luaL_checkinteger(L, 1),
                               "Native.setArg");
            return 0;
        }

        int nativeArgPtr(lua_State *L) {
            lua_pushlightuserdata(L, argumentAddress(L, 1, "Native.argptr"));
            return 1;
        }

        int nativeFnCount(lua_State *L) {
            lua_pushinteger(L, augment_fn_count(luaL_checkstring(L, 1)));
            return 1;
        }

        int nativeFnMangled(lua_State *L) {
            const char *mangled = augment_fn_mangled(luaL_checkstring(L, 1), luaL_checkinteger(L, 2));
            if (mangled)
                lua_pushstring(L, mangled);
            else
                lua_pushnil(L);
            return 1;
        }

        int nativeFnLoc(lua_State *L) {
            const char *location = augment_fn_loc(luaL_checkstring(L, 1), luaL_checkinteger(L, 2));
            lua_pushstring(L, location ? location : "");
            return 1;
        }

        int nativeResolveSig(lua_State *L) {
            const char *mangled = augment_resolve_sig(luaL_checkstring(L, 1), luaL_checkstring(L, 2));
            if (mangled)
                lua_pushstring(L, mangled);
            else
                lua_pushnil(L);
            return 1;
        }

        int nativeSelfView(lua_State *L) {
            const char *view = augment_fn_self_view(luaL_checkstring(L, 1));
            lua_pushstring(L, view ? view : "");
            return 1;
        }

        int nativeRetKind(lua_State *L) {
            const char *kind = augment_fn_ret(luaL_checkstring(L, 1));
            lua_pushstring(L, kind ? kind : "void");
            return 1;
        }

        const char *orEmpty(const char *text) {
            return text ? text : "";
        }

        int nativeParams(lua_State *L) {
            const AugmentArg *args = nullptr;
            const int count = augment_fn_params(luaL_checkstring(L, 1), &args);
            lua_createtable(L, count, 0);
            for (int i = 0; i < count && args; ++i) {
                lua_createtable(L, 0, 3);
                lua_pushstring(L, orEmpty(args[i].name));
                lua_setfield(L, -2, "name");
                lua_pushstring(L, orEmpty(args[i].kind));
                lua_setfield(L, -2, "kind");
                lua_pushstring(L, orEmpty(args[i].view));
                lua_setfield(L, -2, "view");
                lua_rawseti(L, -2, i + 1);
            }
            return 1;
        }

        int nativeFields(lua_State *L) {
            const AugmentField *fields = nullptr;
            const int count = augment_struct_fields(luaL_checkstring(L, 1), &fields);
            lua_createtable(L, count, 0);
            for (int i = 0; i < count && fields; ++i) {
                lua_createtable(L, 0, 5);
                lua_pushstring(L, orEmpty(fields[i].name));
                lua_setfield(L, -2, "name");
                lua_pushinteger(L, static_cast<int>(fields[i].offset));
                lua_setfield(L, -2, "offset");
                lua_pushstring(L, orEmpty(fields[i].kind));
                lua_setfield(L, -2, "kind");
                lua_pushinteger(L, fields[i].len);
                lua_setfield(L, -2, "len");
                lua_pushstring(L, orEmpty(fields[i].view));
                lua_setfield(L, -2, "view");
                lua_rawseti(L, -2, i + 1);
            }
            return 1;
        }

        int nativeEnumValues(lua_State *L) {
            const AugmentEnumVal *values = nullptr;
            const int count = augment_enum_values(luaL_checkstring(L, 1), &values);
            lua_createtable(L, 0, count);
            for (int i = 0; i < count && values; ++i) {
                if (!values[i].name)
                    continue;
                lua_pushnumber(L, static_cast<double>(values[i].value));
                lua_setfield(L, -2, values[i].name);
            }
            return 1;
        }

        int nativeGlobal(lua_State *L) {
            const char *kind = nullptr;
            void *address = nullptr;
            if (!augment_global_addr(luaL_checkstring(L, 1), &kind, &address) || !address)
                lua_pushnil(L);
            else
                lua_pushlightuserdata(L, address);
            return 1;
        }

        int nativeRegister(lua_State *L) {
            const char *symbol = luaL_checkstring(L, 1);
            const char *phaseName = luaL_checkstring(L, 2);
            luaL_checktype(L, 3, LUA_TFUNCTION);
            const int priority = luaL_optinteger(L, 4, 0);
            const char *tag = luaL_optstring(L, 5, "");

            const auto phase = hooks::parsePhase(phaseName);
            if (!phase)
                luaL_error(L, "Native.register: unknown phase '%s'", phaseName);

            hooks::LuaHook hook;
            hook.symbol = symbol;
            hook.phase = *phase;
            hook.priority = priority;
            hook.tag = tag;
            hook.fnRef = lua_ref(L, 3);

            std::string error;
            const std::string &modId = activeModId();
            const int id = hooks::add(modId, std::move(hook), error);
            if (id == 0) {
                if (modId.empty())
                    luaL_error(L, "Native.register: %s", error.c_str());
                lua_pushnil(L);
                lua_pushstring(L, error.c_str());
                return 2;
            }
            lua_pushinteger(L, id);
            return 1;
        }

        int nativeUnregister(lua_State *L) {
            lua_pushboolean(L, hooks::remove(luaL_checkinteger(L, 1), activeModId()));
            return 1;
        }
    }

    int openAugmentNative(lua_State *L) {
        lua_createtable(L, 0, 20);
        lua::setFunction(L, "fnCount", nativeFnCount);
        lua::setFunction(L, "fnMangled", nativeFnMangled);
        lua::setFunction(L, "fnLoc", nativeFnLoc);
        lua::setFunction(L, "resolveSig", nativeResolveSig);
        lua::setFunction(L, "params", nativeParams);
        lua::setFunction(L, "selfView", nativeSelfView);
        lua::setFunction(L, "retKind", nativeRetKind);
        lua::setFunction(L, "fields", nativeFields);
        lua::setFunction(L, "enumValues", nativeEnumValues);
        lua::setFunction(L, "global", nativeGlobal);
        lua::setFunction(L, "read", lua::readMemory);
        lua::setFunction(L, "write", lua::writeMemory);
        lua::setFunction(L, "readStr", lua::readString);
        lua::setFunction(L, "writeStr", lua::writeString);
        lua::setFunction(L, "arg", nativeArg);
        lua::setFunction(L, "setArg", nativeSetArg);
        lua::setFunction(L, "argptr", nativeArgPtr);
        lua::setFunction(L, "register", nativeRegister);
        lua::setFunction(L, "unregister", nativeUnregister);
        lua_setreadonly(L, -1, true);
        return 1;
    }

    int openAugmentHook(lua_State *L) {
        if (!lua::loadSharedModule(L, "Augment.Hook", augment_hook_luau, augment_hook_luau_len))
            luaL_error(L, "Augment.Hook: failed to load");
        if (lua_istable(L, -1))
            lua_setreadonly(L, -1, true);
        return 1;
    }

    void registerAugmentModules() {
        petrichor::luau_register_module("Augment.Native", openAugmentNative);
        petrichor::luau_register_module("Augment.Mixin", openAugmentMixin);
        petrichor::luau_register_module("Augment.Hook", openAugmentHook);
        timers::registerModules();
    }
}
