#include "cr/mod/game_api.hpp"

#include "cr/mod/api/shaders.hpp"

#include <lua.h>
#include <lualib.h>

namespace cr::mod {

int openCourageGame(lua_State *L) {
    lua_createtable(L, 0, 4);

    openCouragePlayer(L);
    lua_setfield(L, -2, "player");

    openCourageWorld(L);
    lua_setfield(L, -2, "world");

    api::openCourageShaders(L);
    lua_setfield(L, -2, "shaders");

    openCourageAssets(L);
    lua_setfield(L, -2, "assets");

    return 1;
}

} // namespace cr::mod
