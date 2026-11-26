#include "cr/mod/game_api.hpp"

#include "cr/mod/api/component.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"

#include "SSystem/SComponent/c_sxyz.h"
#include "SSystem/SComponent/c_xyz.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_stage.h"
#include "f_op/f_op_actor_mng.h"
#include "f_pc/f_pc_layer.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_leaf.h"
#include "f_pc/f_pc_name.h"
#include "f_pc/f_pc_profile.h"

#include <lua.h>
#include <lualib.h>

#include <cmath>
#include <optional>
#include <string_view>
#include <unordered_map>

namespace cr::mod {
    namespace {
        struct ProcName {
            const char *name;
            int id;
        };

        constexpr ProcName kProcNames[] = {
#include "cr_proc_names_inc.h"
        };

        const std::unordered_map<std::string_view, int> &procIdsByName() {
            static const std::unordered_map<std::string_view, int> sMap = [] {
                std::unordered_map<std::string_view, int> map;
                map.reserve(std::size(kProcNames));
                for (const ProcName &entry: kProcNames)
                    map.emplace(entry.name, entry.id);
                return map;
            }();
            return sMap;
        }

        const std::unordered_map<int, const char *> &procNamesById() {
            static const std::unordered_map<int, const char *> sMap = [] {
                std::unordered_map<int, const char *> map;
                map.reserve(std::size(kProcNames));
                for (const ProcName &entry: kProcNames)
                    map.emplace(entry.id, entry.name);
                return map;
            }();
            return sMap;
        }

        std::optional<int> procIdOf(std::string_view name) {
            if (name.starts_with("PROC_"))
                name.remove_prefix(5);
            else if (name.starts_with("fpcNm_") && name.ends_with("_e") && name.size() > 8)
                name = name.substr(6, name.size() - 8);

            const auto &map = procIdsByName();
            if (const auto it = map.find(name); it != map.end())
                return it->second;
            return std::nullopt;
        }

        std::optional<int> procIdAt(lua_State *L, int index) {
            if (lua_type(L, index) == LUA_TNUMBER) {
                const double value = lua_tonumber(L, index);
                if (value >= 0 && value < static_cast<double>(fpcNm_MAX_NUM) && std::floor(value) == value)
                    return static_cast<int>(value);
                return std::nullopt;
            }
            return procIdOf(luaL_checkstring(L, index));
        }

        u32 checkParams(lua_State *L, int index) {
            const double value = luaL_optnumber(L, index, 0);
            if (!(value >= -2147483648.0 && value <= 4294967295.0))
                luaL_error(L, "actor parameters %g are out of range", value);
            if (value < 0)
                return static_cast<u32>(static_cast<s32>(value));
            return static_cast<u32>(value);
        }

        int pushFailure(lua_State *L, const char *reason) {
            lua_pushnil(L);
            lua_pushstring(L, reason);
            return 2;
        }

        bool isActorProfile(int procName) {
            if (procName < 0 || procName >= fpcNm_MAX_NUM || !g_fpcPf_ProfileList_p)
                return false;
            const process_profile_definition *profile = fpcPf_Get(static_cast<s16>(procName));
            if (!profile || profile->methods != &g_fpcLf_Method.base)
                return false;
            const auto *leaf = reinterpret_cast<const leaf_process_profile_definition *>(profile);
            return leaf->sub_method == &g_fopAc_Method.base;
        }

        int spawnAt(lua_State *L, s16 procName, s8 argument, int firstNumber, int paramsIndex) {
            if (!isActorProfile(procName))
                return pushFailure(L, "the process is not an actor");
            const cXyz position(static_cast<f32>(luaL_checknumber(L, firstNumber)),
                                static_cast<f32>(luaL_checknumber(L, firstNumber + 1)),
                                static_cast<f32>(luaL_checknumber(L, firstNumber + 2)));
            const int angleY = luaL_optinteger(L, firstNumber + 3, 0);
            int room = luaL_optinteger(L, firstNumber + 4, -1);
            const u32 params = checkParams(L, paramsIndex);
            if (angleY < -32768 || angleY > 65535)
                luaL_error(L, "angle %d is out of range", angleY);
            if (room > 127)
                luaL_error(L, "room %d is out of range", room);

            fopAc_ac_c *anchor = dComIfGp_getLinkPlayer();
            if (!anchor || !anchor->layer_tag.layer)
                return pushFailure(L, "no player is loaded");
            if (room < 0)
                room = fopAcM_GetRoomNo(anchor);

            const csXyz angle(0, static_cast<s16>(angleY), 0);
            layer_class *previous = fpcLy_CurrentLayer();
            fpcLy_SetCurrentLayer(anchor->layer_tag.layer);
            const fpc_ProcID id = fopAcM_create(procName, params, &position, room, &angle, nullptr, argument);
            fpcLy_SetCurrentLayer(previous);

            if (id == fpcM_ERROR_PROCESS_ID_e)
                return pushFailure(L, "the game refused to create the actor");
            lua_pushnumber(L, static_cast<double>(id));
            return 1;
        }

        int actorsSpawn(lua_State *L) {
            requireGameReady(L, "Actors.spawn");
            const char *name = luaL_checkstring(L, 1);
            dStage_objectNameInf *info = dStage_searchName(name);
            if (!info)
                return pushFailure(L, "unknown stage actor name");
            return spawnAt(L, info->procname, info->argument, 2, 7);
        }

        int actorsSpawnId(lua_State *L) {
            requireGameReady(L, "Actors.spawn_id");
            const auto proc = procIdAt(L, 1);
            if (!proc)
                luaL_error(L, "Actors.spawn_id: unknown process '%s'", luaL_tolstring(L, 1, nullptr));
            const int argument = luaL_optinteger(L, 8, -1);
            if (argument < -128 || argument > 127)
                luaL_error(L, "Actors.spawn_id: argument %d is out of range", argument);
            return spawnAt(L, static_cast<s16>(*proc), static_cast<s8>(argument), 2, 7);
        }

        int actorsProcId(lua_State *L) {
            const auto proc = procIdAt(L, 1);
            if (proc)
                lua_pushinteger(L, *proc);
            else
                lua_pushnil(L);
            return 1;
        }

        int actorsProcName(lua_State *L) {
            const auto &map = procNamesById();
            const auto it = map.find(luaL_checkinteger(L, 1));
            if (it != map.end())
                lua_pushstring(L, it->second);
            else
                lua_pushnil(L);
            return 1;
        }

        int actorsProcOf(lua_State *L) {
            void *actor = lua::checkPointer(L, 1, "Actors.proc_of");
            if (!fopAc_IsActor(actor)) {
                lua_pushnil(L);
                return 1;
            }
            auto *ac = static_cast<fopAc_ac_c*>(actor);
            if (fopAcM_SearchByID(fopAcM_GetID(ac)) != ac) {
                lua_pushnil(L);
                return 1;
            }
            lua_pushinteger(L, fopAcM_GetProfName(actor));
            return 1;
        }
        int actorsAddComponent(lua_State *L) {
            void *actor = lua::checkPointer(L, 1, "Actors.add_component");
            const char *name = luaL_checkstring(L, 2);
            luaL_checktype(L, 3, LUA_TTABLE);
            if (!fopAc_IsActor(actor)) {
                lua_pushboolean(L, 0);
                return 1;
            }
            lua_pushvalue(L, 3);
            int ref = lua_ref(L, -1);
            lua_pop(L, 1);
            bool ok = api::ComponentManager::instance().add(static_cast<fopAc_ac_c*>(actor), name, activeModId(), ref);
            lua_pushboolean(L, ok ? 1 : 0);
            return 1;
        }

        int actorsRemoveComponent(lua_State *L) {
            void *actor = lua::checkPointer(L, 1, "Actors.remove_component");
            const char *name = luaL_checkstring(L, 2);
            if (!fopAc_IsActor(actor)) {
                lua_pushboolean(L, 0);
                return 1;
            }
            bool ok = api::ComponentManager::instance().remove(static_cast<fopAc_ac_c*>(actor), name);
            lua_pushboolean(L, ok ? 1 : 0);
            return 1;
        }

        int actorsGetComponent(lua_State *L) {
            void *actor = lua::checkPointer(L, 1, "Actors.get_component");
            const char *name = luaL_checkstring(L, 2);
            if (!fopAc_IsActor(actor)) {
                lua_pushnil(L);
                return 1;
            }
            int ref = api::ComponentManager::instance().get(static_cast<fopAc_ac_c*>(actor), name);
            if (ref == LUA_NOREF) {
                lua_pushnil(L);
                return 1;
            }
            lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
            return 1;
        }

        int actorsHasComponent(lua_State *L) {
            void *actor = lua::checkPointer(L, 1, "Actors.has_component");
            const char *name = luaL_checkstring(L, 2);
            if (!fopAc_IsActor(actor)) {
                lua_pushboolean(L, 0);
                return 1;
            }
            lua_pushboolean(L, api::ComponentManager::instance().has(static_cast<fopAc_ac_c*>(actor), name) ? 1 : 0);
            return 1;
        }
    }

    int openCourageActors(lua_State *L) {
        lua_createtable(L, 0, 9);
        lua::setFunction(L, "spawn", actorsSpawn);
        lua::setFunction(L, "spawn_id", actorsSpawnId);
        lua::setFunction(L, "proc_id", actorsProcId);
        lua::setFunction(L, "proc_name", actorsProcName);
        lua::setFunction(L, "proc_of", actorsProcOf);
        lua::setFunction(L, "add_component", actorsAddComponent);
        lua::setFunction(L, "remove_component", actorsRemoveComponent);
        lua::setFunction(L, "get_component", actorsGetComponent);
        lua::setFunction(L, "has_component", actorsHasComponent);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}