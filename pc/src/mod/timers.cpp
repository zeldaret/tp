#include "cr/mod/timers.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"

#include <lua.h>
#include <lualib.h>
#include <petrichor/petrichor.h>

#include "prelude_courage_timer_inc.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace cr::mod::timers {
    namespace {
        struct Timer {
            std::string owner;
            int fnRef = LUA_NOREF;
            int remaining = 1;
            int interval = 1;
            unsigned int createdFrame = 0;
            bool repeating = false;
        };

        std::map<int, Timer> sTimers;
        int sNextId = 1;
        unsigned int sFrame = 0;

        void unrefFunction(int fnRef) {
            if (fnRef == LUA_NOREF || fnRef == LUA_REFNIL)
                return;
            if (lua_State *L = petrichor::lua_state())
                lua_unref(L, fnRef);
        }

        int checkFrames(lua_State *L, int index) {
            return std::max(1, luaL_checkinteger(L, index));
        }

        int schedule(lua_State *L, int delay, int interval, bool repeating, int fnIndex) {
            luaL_checktype(L, fnIndex, LUA_TFUNCTION);
            const std::string &owner = activeModId();
            if (owner.empty())
                luaL_error(L, "frame timers must be created while the mod loads or from its own callbacks (no active mod, "
                       "async task callbacks lose the mod context)");

            Timer timer;
            timer.owner = owner;
            timer.remaining = delay;
            timer.interval = interval;
            timer.repeating = repeating;
            timer.createdFrame = sFrame;
            timer.fnRef = lua_ref(L, fnIndex);

            const int id = sNextId++;
            sTimers.emplace(id, std::move(timer));
            lua_pushinteger(L, id);
            return 1;
        }

        int frameAfter(lua_State *L) {
            const int frames = checkFrames(L, 1);
            return schedule(L, frames, frames, false, 2);
        }

        int frameEvery(lua_State *L) {
            const int frames = checkFrames(L, 1);
            return schedule(L, frames, frames, true, 2);
        }

        int frameAfterThenEvery(lua_State *L) {
            return schedule(L, checkFrames(L, 1), checkFrames(L, 2), true, 3);
        }

        bool cancelTimer(int id) {
            const auto it = sTimers.find(id);
            if (it == sTimers.end())
                return false;
            unrefFunction(it->second.fnRef);
            sTimers.erase(it);
            return true;
        }

        int frameCancel(lua_State *L) {
            const int id = luaL_checkinteger(L, 1);
            const auto it = sTimers.find(id);
            const std::string &requester = activeModId();
            if (it == sTimers.end() || requester.empty() || it->second.owner != requester) {
                lua_pushboolean(L, 0);
                return 1;
            }
            lua_pushboolean(L, cancelTimer(id));
            return 1;
        }

        int frameActive(lua_State *L) {
            lua_pushboolean(L, sTimers.contains(luaL_checkinteger(L, 1)));
            return 1;
        }

        struct TimerCall {
            const std::string *owner = nullptr;
            int fnRef = LUA_NOREF;
            int id = 0;
        };

        int timerTrampoline(lua_State *T) {
            const auto *call = static_cast<const TimerCall *>(lua_touserdata(T, 1));
            ModScope scope(*call->owner);
            lua_rawgeti(T, LUA_REGISTRYINDEX, call->fnRef);
            lua_pushinteger(T, call->id);
            lua::protectedCall(T, 1, 0, *call->owner, "frame timer");
            return 0;
        }

        void runDue(unsigned int frame) {
            if (sTimers.empty())
                return;
            lua_State *T = lua::callbackThread();
            if (!T)
                return;

            std::vector<int> due;
            for (auto &[id, timer]: sTimers) {
                if (timer.createdFrame != frame && --timer.remaining <= 0)
                    due.push_back(id);
            }

            for (const int id: due) {
                auto it = sTimers.find(id);
                if (it == sTimers.end())
                    continue;
                const std::string owner = it->second.owner;
                const int fnRef = it->second.fnRef;
                const bool oneShot = !it->second.repeating;
                if (oneShot)
                    sTimers.erase(it);
                else
                    it->second.remaining = it->second.interval;

                TimerCall call{&owner, fnRef, id};
                lua::runProtected(T, &timerTrampoline, &call, owner, "frame timer");

                if (oneShot)
                    unrefFunction(fnRef);
            }
        }

        int boundCallback(lua_State *L) {
            const int nargs = lua_gettop(L);
            std::size_t ownerLength = 0;
            const char *owner = lua_tolstring(L, lua_upvalueindex(1), &ownerLength);
            const std::string ownerId(owner ? owner : "", owner ? ownerLength : 0);
            ModScope scope(ownerId);
            lua_pushvalue(L, lua_upvalueindex(2));
            lua_insert(L, 1);
            lua_pushboolean(L, lua::protectedCall(L, nargs, 0, ownerId, "timer callback"));
            return 1;
        }

        int bindCallback(lua_State *L) {
            luaL_checktype(L, 1, LUA_TFUNCTION);
            const std::string &owner = activeModId();
            if (owner.empty()) {
                lua_pushvalue(L, 1);
                return 1;
            }
            lua_pushlstring(L, owner.data(), owner.size());
            lua_pushvalue(L, 1);
            lua_pushcclosure(L, boundCallback, "timerCallback", 2);
            return 1;
        }
    }

    int openFrameTimer(lua_State *L) {
        lua_createtable(L, 0, 5);
        lua::setFunction(L, "after", frameAfter);
        lua::setFunction(L, "every", frameEvery);
        lua::setFunction(L, "after_then_every", frameAfterThenEvery);
        lua::setFunction(L, "cancel", frameCancel);
        lua::setFunction(L, "active", frameActive);
        lua_setreadonly(L, -1, true);
        return 1;
    }

    int openCourageTimer(lua_State *L) {
        if (!lua::loadSharedModule(L, "Courage.Timer", courage_timer_luau, courage_timer_luau_len) || !
            lua_isfunction(L, -1))
            luaL_error(L, "Courage.Timer: failed to load");
        lua_createtable(L, 0, 1);
        lua::setFunction(L, "bind", bindCallback);
        lua_call(L, 1, 1);
        if (lua_istable(L, -1))
            lua_setreadonly(L, -1, true);
        return 1;
    }

    void registerModules() {
        petrichor::luau_register_module("Courage.FrameTimer", openFrameTimer);
        petrichor::luau_register_module("Courage.Timer", openCourageTimer);
    }

    void tick() {
        runDue(sFrame);
        ++sFrame;
    }

    void releaseMod(std::string_view modId) {
        for (auto it = sTimers.begin(); it != sTimers.end();) {
            if (it->second.owner == modId) {
                unrefFunction(it->second.fnRef);
                it = sTimers.erase(it);
            } else {
                ++it;
            }
        }
    }

    void reset() {
        sTimers.clear();
        sNextId = 1;
        sFrame = 0;
    }
}
