#ifndef CR_MOD_TIMERS_HPP
#define CR_MOD_TIMERS_HPP

#include <string_view>

struct lua_State;

namespace cr::mod::timers {
    int openFrameTimer(lua_State *L);

    int openCourageTimer(lua_State *L);

    void registerModules();

    void tick();

    void releaseMod(std::string_view modId);

    void reset();
}

#endif
