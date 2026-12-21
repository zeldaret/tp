#include "cr/mod/game_api.hpp"

#include "cr/mod/api/stage.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/runtime.hpp"

#if CR_UI_CREACT
#include "cr/ui/overlay.hpp"
#endif

#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"
#include "f_op/f_op_view.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_lib.h"
#include "m_Do/m_Do_mtx.h"
#include "dolphin/dvd.h"

#include <lua.h>
#include <lualib.h>

#include <algorithm>
#include <cstdio>
#include <string_view>

namespace cr::mod {
    void reloadAudio() {
        mDoAud_requestSoundReload();
    }

    bool reloadScene() {
        fopAc_ac_c *player = dComIfGp_getPlayer(0);
        daAlink_c *link = daAlink_getAlinkActorClass();
        if (!inPlayScene() || !player || !link || dComIfGp_isEnableNextStage())
            return false;

        dComIfGs_setTurnRestart(player->current.pos, player->shape_angle.y, fopAcM_GetRoomNo(player),
                                fopAcM_GetParam(player));
        if (const view_class *camera = reinterpret_cast<view_class *>(dComIfGp_getCamera(0))) {
            dComIfGs_getTurnRestart().setCameraEye(camera->lookat.eye);
            dComIfGs_getTurnRestart().setCameraCtr(camera->lookat.center);
            dComIfGs_getTurnRestart().setCameraUp(camera->lookat.up);
            dComIfGs_getTurnRestart().setCameraFvy(camera->fovy);
        }

        u32 lastMode = 0;
        link->setLastSceneMode(&lastMode);
        dSv_info_c *info = dComIfGs_getSaveInfo();
        info->getRestart().setLastSceneInfo(0.0f, lastMode, 0);
        dComIfGp_setSuppressWorldChangeOut(true);
        dComIfGp_setReloadResidentArchives(true);
        dComIfGp_setNextStage(dComIfGp_getStartStageName(), -2, dComIfGs_getTurnRestartRoomNo(), -1, 0.0f, 0, 0, 9, 0,
                              1, 0);
        info->getRestart().setLastSceneInfo(0.0f, lastMode, 0);
        return true;
    }

    namespace {
        constexpr std::size_t kMaxStageNameLength = 7;

        bool validStageName(std::string_view name) {
            return std::all_of(name.begin(), name.end(), [](char c) {
                return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
            });
        }

        bool stageExists(std::string_view name) {
            if (api::StageManager::instance().hasStage(name))
                return true;
            char path[48];
            std::snprintf(path, sizeof(path), "/res/Stage/%.*s/Stg_00.arc", static_cast<int>(name.size()), name.data());
            return DVDConvertPathToEntrynum(path) >= 0;
        }

        int currentStage(lua_State *L) {
            const char *stage = gameReady() ? dComIfGp_getStartStageName() : nullptr;
            if (stage && stage[0])
                lua_pushstring(L, stage);
            else
                lua_pushnil(L);
            return 1;
        }

        int currentLayer(lua_State *L) {
            if (!inPlayScene()) {
                lua_pushnil(L);
                return 1;
            }
            lua_pushinteger(L, dComIfG_play_c::getLayerNo(0));
            return 1;
        }

        int currentRoom(lua_State *L) {
            const int room = inPlayScene() ? dComIfGp_roomControl_getStayNo() : -1;
            if (room >= 0)
                lua_pushinteger(L, room);
            else
                lua_pushnil(L);
            return 1;
        }

        int warp(lua_State *L) {
            requireGameReady(L, "World.warp");
            std::size_t length = 0;
            const char *stage = luaL_checklstring(L, 1, &length);
            if (length == 0 || length > kMaxStageNameLength || !validStageName(std::string_view(stage, length)))
                luaL_error(L, "World.warp: stage name must be 1 to %d letters, digits or underscores",
                       static_cast<int>(kMaxStageNameLength));
            const int point = luaL_checkinteger(L, 2);
            const int room = luaL_checkinteger(L, 3);
            const int layer = luaL_optinteger(L, 4, -1);
            if (point < -32768 || point > 32767)
                luaL_error(L, "World.warp: point %d is out of range", point);
            if (room < -128 || room > 127)
                luaL_error(L, "World.warp: room %d is out of range", room);
            if (layer < -1 || layer > 14)
                luaL_error(L, "World.warp: layer %d is out of range (-1..14)", layer);
            if (!inPlayScene() || !dComIfGp_getPlayer(0))
                luaL_error(L, "World.warp: no stage is loaded");
            if (dComIfGp_isEnableNextStage())
                luaL_error(L, "World.warp: a stage change is already pending");
            if (!stageExists(std::string_view(stage, length)))
                luaL_error(L, "World.warp: stage '%s' does not exist", stage);

            dComIfGp_setNextStage(stage, static_cast<s16>(point), static_cast<s8>(room), static_cast<s8>(layer));
            return 0;
        }

        int project(lua_State *L) {
            Vec source;
            source.x = static_cast<f32>(luaL_checknumber(L, 1));
            source.y = static_cast<f32>(luaL_checknumber(L, 2));
            source.z = static_cast<f32>(luaL_checknumber(L, 3));

            view_class *view = gameReady() ? dComIfGd_getView() : nullptr;
            if (!view) {
                lua_pushnil(L);
                return 1;
            }

            Vec screen;
            mDoLib_project(&source, &screen);
            Vec viewSpace;
            cMtx_multVec(view->viewMtx, &source, &viewSpace);

            lua_pushnumber(L, screen.x);
            lua_pushnumber(L, screen.y);
            lua_pushnumber(L, screen.z);
            lua_pushboolean(L, viewSpace.z < 0.0f ? 1 : 0);
            return 4;
        }

        int viewport(lua_State *L) {
            view_port_class *port = gameReady() ? dComIfGd_getViewport() : nullptr;
            if (!port) {
                lua_pushnil(L);
                return 1;
            }
            lua_pushnumber(L, port->width);
            lua_pushnumber(L, port->height);
            return 2;
        }

        bool overlayVisible() {
#if CR_UI_CREACT
            return ui::overlay().visible();
#else
            return false;
#endif
        }

        int registerStage(lua_State *L) {
            const char *name = luaL_checkstring(L, 1);
            luaL_checktype(L, 2, LUA_TTABLE);

            std::string_view nameView(name);
            if (nameView.empty() || nameView.size() > kMaxStageNameLength || !validStageName(nameView)) {
                luaL_error(L, "World.register_stage: stage name must be 1 to %d alphanumeric characters",
                           static_cast<int>(kMaxStageNameLength));
            }

            api::StageDefinition def;
            def.name = name;
            def.modId = std::string(activeModId());

            lua_getfield(L, 2, "title");
            if (lua_isstring(L, -1)) def.title = lua_tostring(L, -1);
            lua_pop(L, 1);

            lua_getfield(L, 2, "path");
            if (lua_isstring(L, -1)) def.arcPath = lua_tostring(L, -1);
            lua_pop(L, 1);

            lua_getfield(L, 2, "dark_world");
            if (lua_isboolean(L, -1)) def.darkWorld = lua_toboolean(L, -1) != 0;
            lua_pop(L, 1);

            lua_getfield(L, 2, "default_camera");
            if (lua_isnumber(L, -1)) def.defaultCamera = static_cast<int>(lua_tointeger(L, -1));
            lua_pop(L, 1);

            lua_getfield(L, 2, "room_heaps");
            if (lua_istable(L, -1)) {
                lua_pushnil(L);
                while (lua_next(L, -2) != 0) {
                    if (lua_isnumber(L, -2) && lua_isnumber(L, -1)) {
                        int room = static_cast<int>(lua_tointeger(L, -2));
                        uint32_t size = static_cast<uint32_t>(lua_tointeger(L, -1));
                        def.roomHeaps[room] = size;
                    }
                    lua_pop(L, 1);
                }
            }
            lua_pop(L, 1);

            bool ok = api::StageManager::instance().registerStage(std::move(def));
            lua_pushboolean(L, ok ? 1 : 0);
            return 1;
        }

        int unregisterStage(lua_State *L) {
            const char *name = luaL_checkstring(L, 1);
            bool ok = api::StageManager::instance().unregisterStage(name);
            lua_pushboolean(L, ok ? 1 : 0);
            return 1;
        }

        int hasControl(lua_State *L) {
            const bool control = inPlayScene() && dComIfGp_getPlayer(0) && !dComIfGp_isPauseFlag() && !overlayVisible()
                                 &&
                                 !dComIfGp_event_runCheck() && !dComIfGp_isEnableNextStage();
            lua_pushboolean(L, control ? 1 : 0);
            return 1;
        }
    }

    int openCourageWorld(lua_State *L) {
        lua_createtable(L, 0, 9);
        lua::setFunction(L, "current_stage", currentStage);
        lua::setFunction(L, "current_layer", currentLayer);
        lua::setFunction(L, "current_room", currentRoom);
        lua::setFunction(L, "warp", warp);
        lua::setFunction(L, "project", project);
        lua::setFunction(L, "viewport", viewport);
        lua::setFunction(L, "has_control", hasControl);
        lua::setFunction(L, "register_stage", registerStage);
        lua::setFunction(L, "unregister_stage", unregisterStage);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
