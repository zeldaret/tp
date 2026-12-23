#include "cr/mod/mod_ui.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/ui/overlay.hpp"

#include <lua.h>
#include <lualib.h>
#include <petrichor/luau.h>

#include "prelude_courage_settings_inc.h"

#include <cstring>
#include <string_view>
#include <vector>

namespace cr::mod::modui {
    namespace {
        constexpr std::size_t kMaxStateBytes = 1u << 20;
        constexpr const char *kModuleKey = "_cr_courage_ui";
        constexpr std::size_t kMaxToastTitle = 40;
        constexpr std::size_t kMaxToastDetail = 52;

        std::vector<ModUiPanel> sListScratch;

        void dropMethodSelf(lua_State *L) {
            if (lua_gettop(L) < 1 || !lua_istable(L, 1))
                return;
            lua_getfield(L, LUA_REGISTRYINDEX, kModuleKey);
            const bool self = lua_rawequal(L, 1, -1) != 0;
            lua_pop(L, 1);
            if (self)
                lua_remove(L, 1);
        }

        int ownerArgs(lua_State *L, const char *what, int argCount = 0) {
            if (activeModId().empty())
                luaL_error(L, "%s must be called while the mod loads or from its own callbacks (no active mod)", what);
            if (!validModId(activeModId()))
                luaL_error(L, "%s: mod id '%s' contains ':', which the mod UI does not support", what,
                       activeModId().c_str());
            dropMethodSelf(L);
            if (lua_gettop(L) <= argCount || lua_type(L, 1) != LUA_TSTRING)
                return 1;
            std::size_t length = 0;
            const char *given = lua_tolstring(L, 1, &length);
            if (std::string_view(given, length) != std::string_view(activeModId()))
                luaL_error(L, "%s: '%s' is not the calling mod '%s', a mod can only drive its own UI", what, given,
                       activeModId().c_str());
            return 2;
        }

        bool pushJsonFunction(lua_State *L, const char *name) {
            lua_getfield(L, LUA_REGISTRYINDEX, "_petrichor_modcache");
            if (!lua_istable(L, -1)) {
                lua_pop(L, 1);
                return false;
            }
            lua_getfield(L, -1, "Petrichor.Json");
            if (!lua_istable(L, -1)) {
                lua_pop(L, 2);
                return false;
            }
            lua_getfield(L, -1, name);
            lua_remove(L, -2);
            lua_remove(L, -2);
            if (!lua_isfunction(L, -1)) {
                lua_pop(L, 1);
                return false;
            }
            return true;
        }

        const char *optionalField(lua_State *L, int table, const char *key, const char *what) {
            lua_getfield(L, table, key);
            if (lua_isnil(L, -1))
                return "";
            if (lua_type(L, -1) != LUA_TSTRING)
                luaL_error(L, "%s: '%s' must be a string, got %s", what, key, luaL_typename(L, -1));
            return lua_tostring(L, -1);
        }

        void pushShowResult(lua_State *L, ShowResult result) {
            lua_pushboolean(L, result != ShowResult::NoBundle);
        }

        int uiShow(lua_State *L) {
            ownerArgs(L, "Courage.UI.show");
            pushShowResult(L, showPanel(activeModId()));
            return 1;
        }

        int uiHide(lua_State *L) {
            ownerArgs(L, "Courage.UI.hide");
            lua_pushboolean(L, hidePanel(activeModId()));
            return 1;
        }

        int uiShowPopup(lua_State *L) {
            ownerArgs(L, "Courage.UI.showPopup");
            pushShowResult(L, showPopup(activeModId()));
            return 1;
        }

        int uiHidePopup(lua_State *L) {
            ownerArgs(L, "Courage.UI.hidePopup");
            lua_pushboolean(L, hidePopup(activeModId()));
            return 1;
        }

        int uiToast(lua_State *L) {
            const int index = ownerArgs(L, "Courage.UI.toast", 1);
            luaL_checktype(L, index, LUA_TTABLE);
            const char *title = optionalField(L, index, "title", "Courage.UI.toast");
            const char *detail = optionalField(L, index, "detail", "Courage.UI.toast");
            const char *tone = optionalField(L, index, "tone", "Courage.UI.toast");
            if (!title[0])
                luaL_error(L, "Courage.UI.toast: 'title' is required");
            if (std::strlen(title) > kMaxToastTitle)
                luaL_error(L, "Courage.UI.toast: 'title' is longer than %d bytes", static_cast<int>(kMaxToastTitle));
            if (std::strlen(detail) > kMaxToastDetail)
                luaL_error(L, "Courage.UI.toast: 'detail' is longer than %d bytes", static_cast<int>(kMaxToastDetail));
            if (!tone[0])
                tone = "info";
            if (std::strcmp(tone, "info") != 0 && std::strcmp(tone, "success") != 0 && std::strcmp(tone, "warn") != 0)
                luaL_error(L, "Courage.UI.toast: tone '%s' must be info, success or warn", tone);
            showToast(activeModId(), title, detail, tone);
            return 0;
        }

        int uiCaptureText(lua_State *L) {
            const int index = ownerArgs(L, "Courage.UI.captureText", 1);
            cr::ui::overlay().setTextCapture(lua_toboolean(L, index) != 0);
            return 0;
        }

        int uiMenuVisible(lua_State *L) {
            ownerArgs(L, "Courage.UI.menuVisible");
            lua_pushboolean(L, cr::ui::overlay().visible() ? 1 : 0);
            return 1;
        }

        int uiIsShown(lua_State *L) {
            ownerArgs(L, "Courage.UI.isShown");
            lua_pushboolean(L, panelShown(activeModId()));
            return 1;
        }

        int uiIsPopupShown(lua_State *L) {
            ownerArgs(L, "Courage.UI.isPopupShown");
            lua_pushboolean(L, popupShown(activeModId()));
            return 1;
        }

        int uiSetState(lua_State *L) {
            const int index = ownerArgs(L, "Courage.UI.setState", 1);
            luaL_checktype(L, index, LUA_TTABLE);
            if (!pushJsonFunction(L, "encode"))
                luaL_error(L, "Courage.UI.setState: Petrichor.Json is unavailable");
            lua_pushvalue(L, index);
            if (lua_pcall(L, 1, 1, 0) != LUA_OK)
                luaL_error(L, "Courage.UI.setState: state is not JSON encodable: %s", lua_tostring(L, -1));
            std::size_t length = 0;
            const char *json = lua_tolstring(L, -1, &length);
            if (!json)
                luaL_error(L, "Courage.UI.setState: JSON encoder returned no string");
            const bool object = length >= 2 && json[0] == '{';
            const bool emptyArray = length == 2 && std::memcmp(json, "[]", 2) == 0;
            if (!object && !emptyArray)
                luaL_error(L, "Courage.UI.setState: state must be a table with string keys");
            if (length > kMaxStateBytes)
                luaL_error(L, "Courage.UI.setState: state is %d bytes, the limit is %d", static_cast<int>(length),
                       static_cast<int>(kMaxStateBytes));
            setState(activeModId(), object ? std::string_view(json, length) : std::string_view("{}"));
            return 0;
        }

        int uiGetState(lua_State *L) {
            ownerArgs(L, "Courage.UI.getState");
            const std::string *state = findState(activeModId());
            if (!state || !pushJsonFunction(L, "decode")) {
                lua_newtable(L);
                return 1;
            }
            lua_pushlstring(L, state->data(), state->size());
            if (lua_pcall(L, 1, 1, 0) != LUA_OK || !lua_istable(L, -1)) {
                lua_pop(L, 1);
                lua_newtable(L);
            }
            return 1;
        }

        int uiRegisterItem(lua_State *L) {
            const int index = ownerArgs(L, "Courage.UI.registerItem", 1);
            luaL_checktype(L, index, LUA_TTABLE);
            const char *id = optionalField(L, index, "id", "Courage.UI.registerItem");
            const char *label = optionalField(L, index, "label", "Courage.UI.registerItem");
            const char *hint = optionalField(L, index, "hint", "Courage.UI.registerItem");
            const char *scope = optionalField(L, index, "scope", "Courage.UI.registerItem");
            if (!id[0])
                luaL_error(L, "Courage.UI.registerItem: 'id' is required");
            if (!label[0])
                luaL_error(L, "Courage.UI.registerItem: 'label' is required");
            if (!scope[0])
                scope = "both";
            if (std::strcmp(scope, "pause") != 0 && std::strcmp(scope, "main") != 0 && std::strcmp(scope, "both") != 0)
                luaL_error(L, "Courage.UI.registerItem: scope '%s' must be pause, main or both", scope);

            const ItemResult result = registerItem(activeModId(), id, label, hint, scope);
            if (result == ItemResult::LimitReached) {
                lua_pushboolean(L, false);
                lua_pushstring(L, "this mod already registered the maximum number of menu items");
                return 2;
            }
            lua_pushboolean(L, true);
            return 1;
        }

        int uiUnregisterItem(lua_State *L) {
            const int index = ownerArgs(L, "Courage.UI.unregisterItem", 1);
            const char *id = luaL_checkstring(L, index);
            lua_pushboolean(L, unregisterItem(activeModId(), id));
            return 1;
        }

        int uiUnregisterItems(lua_State *L) {
            ownerArgs(L, "Courage.UI.unregisterItems");
            unregisterItems(activeModId());
            return 0;
        }

        void pushPanel(lua_State *L, const ModUiPanel &panel) {
            lua_createtable(L, 0, 3);
            lua_pushlstring(L, panel.modId.data(), panel.modId.size());
            lua_setfield(L, -2, "modId");
            lua_pushlstring(L, panel.title.data(), panel.title.size());
            lua_setfield(L, -2, "title");
            lua_pushstring(L, panel.popup ? "popup" : "panel");
            lua_setfield(L, -2, "kind");
        }

        int uiList(lua_State *L) {
            sListScratch = uiPanels();
            lua_createtable(L, static_cast<int>(sListScratch.size()), 0);
            int slot = 1;
            for (const ModUiPanel &panel: sListScratch) {
                pushPanel(L, panel);
                lua_rawseti(L, -2, slot++);
            }
            return 1;
        }
    }

    int openCourageUi(lua_State *L) {
        lua_createtable(L, 0, 15);
        lua::setFunction(L, "show", uiShow);
        lua::setFunction(L, "hide", uiHide);
        lua::setFunction(L, "showPopup", uiShowPopup);
        lua::setFunction(L, "hidePopup", uiHidePopup);
        lua::setFunction(L, "toast", uiToast);
        lua::setFunction(L, "isShown", uiIsShown);
        lua::setFunction(L, "captureText", uiCaptureText);
        lua::setFunction(L, "menuVisible", uiMenuVisible);
        lua::setFunction(L, "isPopupShown", uiIsPopupShown);
        lua::setFunction(L, "setState", uiSetState);
        lua::setFunction(L, "getState", uiGetState);
        lua::setFunction(L, "registerItem", uiRegisterItem);
        lua::setFunction(L, "unregisterItem", uiUnregisterItem);
        lua::setFunction(L, "unregisterItems", uiUnregisterItems);
        lua::setFunction(L, "list", uiList);
        lua_setreadonly(L, -1, true);
        lua_pushvalue(L, -1);
        lua_setfield(L, LUA_REGISTRYINDEX, kModuleKey);
        return 1;
    }

    int openCourageSettings(lua_State *L) {
        if (!lua::loadSharedModule(L, "Courage.Settings", courage_settings_luau, courage_settings_luau_len))
            luaL_error(L, "Courage.Settings: failed to load");
        if (lua_istable(L, -1))
            lua_setreadonly(L, -1, true);
        return 1;
    }
}
