#include "cr/mod/game_api.hpp"

#include "cr/mod/lua_util.hpp"

#include "m_Do/m_Do_controller_pad.h"

#include <SDL3/SDL.h>
#include <lua.h>
#include <lualib.h>

#include <iterator>

namespace cr::mod {
    namespace {
        constexpr int kPadCount = static_cast<int>(std::size(mDoCPd_c::m_cpadInfo));

        struct ButtonName {
            const char *name;
            u32 mask;
        };

        constexpr ButtonName kButtons[] = {
            {"LEFT", PAD_BUTTON_LEFT},
            {"RIGHT", PAD_BUTTON_RIGHT},
            {"DOWN", PAD_BUTTON_DOWN},
            {"UP", PAD_BUTTON_UP},
            {"Z", PAD_TRIGGER_Z},

            {.name = "R", .mask = PAD_TRIGGER_R},
            {"L", PAD_TRIGGER_L},
            {"A", PAD_BUTTON_A},
            {"B", PAD_BUTTON_B},
            {"X", PAD_BUTTON_X},
            {"Y", PAD_BUTTON_Y},
            {"START", PAD_BUTTON_START},
        };

        int padIndex(lua_State *L) {
            const int pad = luaL_optinteger(L, 1, 0);
            return pad >= 0 && pad < kPadCount ? pad : -1;
        }

        int padTrigger(lua_State *L) {
            const int pad = padIndex(L);
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getTrig(static_cast<u32>(pad)));
            return 1;
        }

        int padHold(lua_State *L) {
            const int pad = padIndex(L);
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getHold(static_cast<u32>(pad)));
            return 1;
        }

        int padStick(lua_State *L) {
            const int pad = padIndex(L);
            lua_createtable(L, 0, 4);
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getStickX(static_cast<u32>(pad)));
            lua_setfield(L, -2, "x");
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getStickY(static_cast<u32>(pad)));
            lua_setfield(L, -2, "y");
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getStickValue(static_cast<u32>(pad)));
            lua_setfield(L, -2, "value");
            lua_pushnumber(L, pad < 0 ? 0 : mDoCPd_c::getStickAngle(static_cast<u32>(pad)));
            lua_setfield(L, -2, "angle");
            return 1;
        }

        int keyDown(lua_State *L) {
            const int scancode = luaL_checkinteger(L, 1);
            int count = 0;
            const bool *state = SDL_GetKeyboardState(&count);
            lua_pushboolean(L, state && scancode >= 0 && scancode < count && state[scancode] ? 1 : 0);
            return 1;
        }
    }

    int openCourageInput(lua_State *L) {
        lua_createtable(L, 0, 5);
        lua::setFunction(L, "pad_trigger", padTrigger);
        lua::setFunction(L, "pad_hold", padHold);
        lua::setFunction(L, "stick", padStick);
        lua::setFunction(L, "key_down", keyDown);
        lua_createtable(L, 0, static_cast<int>(std::size(kButtons)));
        for (const ButtonName &button: kButtons) {
            lua_pushnumber(L, button.mask);
            lua_setfield(L, -2, button.name);
        }
        lua_setreadonly(L, -1, true);
        lua_setfield(L, -2, "BUTTON");
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
