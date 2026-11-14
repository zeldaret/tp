#include "cr/mod/game_api.hpp"

#include "cr/mod/lua_util.hpp"
#include "cr/mod/runtime.hpp"

#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_player.h"
#include "d/d_attention.h"
#include "d/d_com_inf_game.h"
#include "f_op/f_op_actor_mng.h"
#include "f_pc/f_pc_manager.h"

#include <lua.h>
#include <lualib.h>

#include <algorithm>

namespace cr::mod {
    namespace {
        fopAc_ac_c *linkActor() {
            if (!gameReady())
                return nullptr;
            return dComIfGp_getLinkPlayer();
        }

        int checkRange(lua_State *L, int index, int minValue, int maxValue, const char *what) {
            const double value = luaL_checknumber(L, index);
            if (!(value >= minValue && value <= maxValue))
                luaL_error(L, "%s: value %g is out of range (%d..%d)", what, value, minValue, maxValue);
            return static_cast<int>(value);
        }

        int getHearts(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getLife());
            return 1;
        }

        int setHearts(lua_State *L) {
            requireGameReady(L, "Player.set_hearts");
            const int life = checkRange(L, 1, 0, 0xFFFF, "Player.set_hearts");
            dComIfGs_setLife(static_cast<u16>(std::min<int>(life, dComIfGs_getMaxLifeGauge())));
            return 0;
        }

        int getMaxHearts(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getMaxLifeGauge());
            return 1;
        }

        int setMaxHearts(lua_State *L) {
            requireGameReady(L, "Player.set_max_hearts");
            constexpr int kPiecesPerHeart = 5;
            constexpr int kQuartersPerHeart = 4;
            constexpr int kMaxPieces = 0xFF;
            const int pieces = dComIfGs_getMaxLife() % kPiecesPerHeart;
            const int maxGauge = (kMaxPieces - pieces) / kPiecesPerHeart * kQuartersPerHeart;
            const int gauge = checkRange(L, 1, kQuartersPerHeart, maxGauge, "Player.set_max_hearts");
            if (gauge % kQuartersPerHeart != 0)
                luaL_error(L, "Player.set_max_hearts: %d is not a whole number of hearts (multiple of 4)", gauge);
            dComIfGs_setMaxLife(static_cast<u8>(gauge / kQuartersPerHeart * kPiecesPerHeart + pieces));
            if (dComIfGs_getLife() > gauge)
                dComIfGs_setLife(static_cast<u16>(gauge));
            return 0;
        }

        int getMagic(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getMagic());
            return 1;
        }

        int setMagic(lua_State *L) {
            requireGameReady(L, "Player.set_magic");
            const int magic = checkRange(L, 1, 0, 0xFF, "Player.set_magic");
            dComIfGs_setMagic(static_cast<u8>(std::min<int>(magic, dComIfGs_getMaxMagic())));
            return 0;
        }

        int getMaxMagic(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getMaxMagic());
            return 1;
        }

        int getRupees(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getRupee());
            return 1;
        }

        int setRupees(lua_State *L) {
            requireGameReady(L, "Player.set_rupees");
            const int rupees = checkRange(L, 1, 0, 0xFFFF, "Player.set_rupees");
            dComIfGs_setRupee(static_cast<u16>(std::min<int>(rupees, dComIfGs_getRupeeMax())));
            return 0;
        }

        int getMaxRupees(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getRupeeMax());
            return 1;
        }

        int getPosition(lua_State *L) {
            fopAc_ac_c *player = linkActor();
            if (!player) {
                lua_pushnil(L);
                return 1;
            }
            const cXyz *position = fopAcM_GetPosition_p(player);
            lua_pushnumber(L, position->x);
            lua_pushnumber(L, position->y);
            lua_pushnumber(L, position->z);
            return 3;
        }

        int actor(lua_State *L) {
            fopAc_ac_c *player = linkActor();
            if (player)
                lua_pushlightuserdata(L, player);
            else
                lua_pushnil(L);
            return 1;
        }

        int attention(lua_State *L) {
            dAttention_c *attention = linkActor() ? dComIfGp_getAttention() : nullptr;
            if (attention)
                lua_pushlightuserdata(L, attention);
            else
                lua_pushnil(L);
            return 1;
        }

        void setBoolean(lua_State *L, const char *key, bool value) {
            lua_pushboolean(L, value ? 1 : 0);
            lua_setfield(L, -2, key);
        }

        void setNumber(lua_State *L, const char *key, double value) {
            lua_pushnumber(L, value);
            lua_setfield(L, -2, key);
        }

        int combatState(lua_State *L) {
            daAlink_c *link = linkActor() ? daAlink_getAlinkActorClass() : nullptr;
            if (!link) {
                lua_pushnil(L);
                return 1;
            }

            const bool swordEquipped = link->checkItemSwordEquip();
            lua_createtable(L, 0, 11);
            setBoolean(L, "sword_equipped", swordEquipped);
            setBoolean(L, "sword_available", link->checkSwordDraw());
            setBoolean(L, "item_equipped", !link->checkNoEquipItem() && !swordEquipped);
            setNumber(L, "equip_item", link->mEquipItem);
            setNumber(L, "proc_id", link->mProcID);
            setBoolean(L, "target_is_enemy", link->checkEnemyAttentionLock() != 0);

            bool lockedOn = false;
            int lockType = -1;
            bool enemyNear = false;
            float enemyDist = 0.0f;
            fopAc_ac_c *target = nullptr;
            if (dAttention_c *attention = dComIfGp_getAttention()) {
                lockedOn = attention->LockonTruth();
                target = attention->LockonTarget(0);
                if (dAttList_c *list = attention->GetLockonList(0))
                    lockType = static_cast<int>(list->mType);
                enemyNear = attention->mEnemyActorID != fpcM_ERROR_PROCESS_ID_e;
                enemyDist = attention->mEnemyDist;
            }
            setBoolean(L, "locked_on", lockedOn);
            setNumber(L, "lock_type", lockType);
            setBoolean(L, "enemy_near", enemyNear);
            setNumber(L, "enemy_dist", enemyDist);
            if (target) {
                lua_pushlightuserdata(L, target);
                lua_setfield(L, -2, "target");
            }
            return 1;
        }

        int facing(lua_State *L) {
            fopAc_ac_c *player = linkActor();
            if (!player) {
                lua_pushnil(L);
                return 1;
            }
            lua_createtable(L, 0, 4);
            setNumber(L, "angle_y", player->shape_angle.y);
            setNumber(L, "move_angle_y", player->current.angle.y);
            setNumber(L, "speed", player->speedF);
            setBoolean(L, "is_wolf", daPy_py_c::checkNowWolf() != 0);
            return 1;
        }
        int eyeGaze(lua_State *L) {
            fopAc_ac_c *player = linkActor();
            daAlink_c *link = player ? static_cast<daAlink_c *>(player) : nullptr;
            if (!link || !link->field_0x2180[0] || !link->field_0x2180[1] || daPy_py_c::checkNowWolf()) {
                lua_pushnil(L);
                return 1;
            }
            lua_createtable(L, 0, 4);
            setBoolean(L, "active", daAlink_matAnm_c::getEyeMoveFlg());
            setNumber(L, "x_left", *link->field_0x2180[0]->getNowOffsetXP());
            setNumber(L, "x_right", *link->field_0x2180[1]->getNowOffsetXP());
            setNumber(L, "y", *link->field_0x2180[0]->getNowOffsetYP());
            return 1;
        }
    }

    int openCouragePlayer(lua_State *L) {
        lua_createtable(L, 0, 16);
        lua::setFunction(L, "get_hearts", getHearts);
        lua::setFunction(L, "set_hearts", setHearts);
        lua::setFunction(L, "get_max_hearts", getMaxHearts);
        lua::setFunction(L, "set_max_hearts", setMaxHearts);
        lua::setFunction(L, "get_magic", getMagic);
        lua::setFunction(L, "set_magic", setMagic);
        lua::setFunction(L, "get_max_magic", getMaxMagic);
        lua::setFunction(L, "get_rupees", getRupees);
        lua::setFunction(L, "set_rupees", setRupees);
        lua::setFunction(L, "get_max_rupees", getMaxRupees);
        lua::setFunction(L, "get_position", getPosition);
        lua::setFunction(L, "actor", actor);
        lua::setFunction(L, "attention", attention);
        lua::setFunction(L, "combat_state", combatState);
        lua::setFunction(L, "facing", facing);
        lua::setFunction(L, "eye_gaze", eyeGaze);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
