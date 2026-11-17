#include "cr/mod/game_api.hpp"
#include "cr/mod/hooks.hpp"

#include "cr/mod/lua_util.hpp"
#include "cr/mod/runtime.hpp"

#include "d/d_camera.h"
#include "d/d_com_inf_game.h"
#include "f_op/f_op_camera_mng.h"

#include <lua.h>
#include <lualib.h>

namespace cr::mod {
    namespace {
        void setVector(lua_State *L, const char *key, const cXyz &value) {
            lua_createtable(L, 0, 3);
            lua_pushnumber(L, value.x);
            lua_setfield(L, -2, "x");
            lua_pushnumber(L, value.y);
            lua_setfield(L, -2, "y");
            lua_pushnumber(L, value.z);
            lua_setfield(L, -2, "z");
            lua_setfield(L, -2, key);
        }

        int cameraFollow(lua_State *L) {
            hooks::cameraFollow = lua_isnil(L, 1) ? nullptr : static_cast<fopAc_ac_c *>(lua::checkPointer(L, 1, "Camera.follow"));
            return 0;
        }

        int cameraState(lua_State *L) {
            camera_process_class *camera = gameReady() ? dComIfGp_getCamera(0) : nullptr;
            if (!camera) {
                lua_pushnil(L);
                return 1;
            }
            const lookat_class &lookat = camera->view.lookat;
            lua_createtable(L, 0, 5);
            setVector(L, "eye", lookat.eye);
            setVector(L, "target", lookat.center);
            setVector(L, "up", lookat.up);
            lua_pushnumber(L, dCam_getAngleY(camera));
            lua_setfield(L, -2, "angle_y");
            lua_pushnumber(L, camera->view.fovy);
            lua_setfield(L, -2, "fovy");
            return 1;
        }
    }

    int openCourageCamera(lua_State *L) {
        lua_createtable(L, 0, 1);
        lua::setFunction(L, "state", cameraState);
        lua::setFunction(L, "follow", cameraFollow);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
