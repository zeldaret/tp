#ifndef CR_MOD_GAME_API_HPP
#define CR_MOD_GAME_API_HPP

#include <string>
#include <string_view>
#include <vector>

struct lua_State;

namespace cr::mod {
    int openCouragePlayer(lua_State *L);

    int openCourageWorld(lua_State *L);

    int openCourageSave(lua_State *L);

    int openCourageActors(lua_State *L);

    int openCourageInput(lua_State *L);

    int openCourageCamera(lua_State *L);

    int openCourageAssets(lua_State *L);

    int openCourageGame(lua_State *L);

    int openCourageHooks(lua_State *L);

    void registerGameModules();

    void shutdownGameModules();

    void requireGameReady(lua_State *L, const char *what);

    bool inPlayScene();

    bool reloadScene();

    void reloadAudio();
}

#endif
