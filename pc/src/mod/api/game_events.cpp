#include "cr/mod/api/game_events.hpp"
#include "cr/mod/game_api.hpp"

#include "cr/mod/lua_util.hpp"
#include "cr/mod/runtime.hpp"

#include "d/d_com_inf_game.h"
#include "d/d_event.h"
#include "f_op/f_op_actor_mng.h"

#include <lua.h>
#include <lualib.h>

namespace cr::mod::api {
    namespace {
        int checkRange(lua_State *L, int index, int minValue, int maxValue, const char *what) {
            const double value = luaL_checknumber(L, index);
            if (!(value >= minValue && value <= maxValue))
                luaL_error(L, "%s: value %g is out of range (%d..%d)", what, value, minValue, maxValue);
            return static_cast<int>(value);
        }

        // Optional actor argument: nil -> nullptr, lightuserdata -> pointer, anything else errors.
        void *optActor(lua_State *L, int index, const char *what) {
            if (lua_isnoneornil(L, index))
                return nullptr;
            if (lua_type(L, index) != LUA_TLIGHTUSERDATA)
                luaL_error(L, "%s: argument %d must be an actor (lightuserdata) or nil", what, index);
            return lua_touserdata(L, index);
        }

        void pushActor(lua_State *L, fopAc_ac_c *actor) {
            if (actor)
                lua_pushlightuserdata(L, actor);
            else
                lua_pushnil(L);
        }

        void setBoolean(lua_State *L, const char *key, bool value) {
            lua_pushboolean(L, value ? 1 : 0);
            lua_setfield(L, -2, key);
        }

        void setNumber(lua_State *L, const char *key, double value) {
            lua_pushnumber(L, value);
            lua_setfield(L, -2, key);
        }

        // Only sets the field when the actor exists, so Lua can test `if s.talk_partner then`.
        void setActorField(lua_State *L, const char *key, fopAc_ac_c *actor) {
            if (!actor)
                return;
            lua_pushlightuserdata(L, actor);
            lua_setfield(L, -2, key);
        }

        int running(lua_State *L) {
            lua_pushboolean(L, gameReady() && dComIfGp_event_runCheck() ? 1 : 0);
            return 1;
        }

        int mode(lua_State *L) {
            lua_pushinteger(L, gameReady() ? dComIfGp_event_getMode() : dEvt_mode_WAIT_e);
            return 1;
        }

        // One call, one consistent snapshot. Prefer this over several separate queries per frame.
        int state(lua_State *L) {
            if (!gameReady()) {
                lua_pushnil(L);
                return 1;
            }

            dEvt_control_c *ev = dComIfGp_getEvent();
            lua_createtable(L, 0, 11);
            setBoolean(L, "running", dComIfGp_event_runCheck() != 0);
            setNumber(L, "mode", dComIfGp_event_getMode());
            setBoolean(L, "talk_xy", dComIfGp_event_chkTalkXY() != 0);
            setNumber(L, "pre_item_no", dComIfGp_event_getPreItemNo());
            setNumber(L, "get_item_no", dComIfGp_event_getGtItm());
            setNumber(L, "cull_rate", dComIfGp_event_getCullRate());
            if (ev) {
                setActorField(L, "pt1", dComIfGp_event_getPt1());
                setActorField(L, "pt2", dComIfGp_event_getPt2());
                setActorField(L, "talk_partner", dComIfGp_event_getTalkPartner());
                setActorField(L, "item_partner", dComIfGp_event_getItemPartner());
                setActorField(L, "door_partner", dComIfGp_event_getDoorPartner());
                setNumber(L, "status", ev->mEventStatus);
                setNumber(L, "event_id", ev->mEventId);
            }
            return 1;
        }

        int checkEventFlag(lua_State *L) {
            const int flag = checkRange(L, 1, 0, 0xFFFF, "GameEvents.check_event_flag");
            lua_pushinteger(L, gameReady() ? dComIfGp_event_chkEventFlag(static_cast<u16>(flag)) : 0);
            return 1;
        }

        int checkHind(lua_State *L) {
            const int flag = checkRange(L, 1, 0, 0xFFFF, "GameEvents.check_hind");
            lua_pushinteger(L, gameReady() ? dComIfGp_event_checkHind(static_cast<u16>(flag)) : 0);
            return 1;
        }

        int getTalkPartner(lua_State *L) {
            pushActor(L, gameReady() ? dComIfGp_event_getTalkPartner() : nullptr);
            return 1;
        }

        int getItemPartner(lua_State *L) {
            pushActor(L, gameReady() ? dComIfGp_event_getItemPartner() : nullptr);
            return 1;
        }

        int getDoorPartner(lua_State *L) {
            pushActor(L, gameReady() ? dComIfGp_event_getDoorPartner() : nullptr);
            return 1;
        }

        int getPt1(lua_State *L) {
            pushActor(L, gameReady() ? dComIfGp_event_getPt1() : nullptr);
            return 1;
        }

        int getPt2(lua_State *L) {
            pushActor(L, gameReady() ? dComIfGp_event_getPt2() : nullptr);
            return 1;
        }

        int getCullRate(lua_State *L) {
            lua_pushnumber(L, gameReady() ? dComIfGp_event_getCullRate() : 0.0f);
            return 1;
        }

        int getPreItemNo(lua_State *L) {
            lua_pushinteger(L, gameReady() ? dComIfGp_event_getPreItemNo() : 0);
            return 1;
        }

        int getGetItemNo(lua_State *L) {
            lua_pushinteger(L, gameReady() ? dComIfGp_event_getGtItm() : 0);
            return 1;
        }

        int moveApproval(lua_State *L) {
            requireGameReady(L, "GameEvents.move_approval");
            void *actor = optActor(L, 1, "GameEvents.move_approval");
            lua_pushinteger(L, dComIfGp_event_moveApproval(actor));
            return 1;
        }

        int onEventFlag(lua_State *L) {
            requireGameReady(L, "GameEvents.on_event_flag");
            dComIfGp_event_onEventFlag(static_cast<u16>(checkRange(L, 1, 0, 0xFFFF, "GameEvents.on_event_flag")));
            return 0;
        }

        int onHindFlag(lua_State *L) {
            requireGameReady(L, "GameEvents.on_hind_flag");
            dComIfGp_event_onHindFlag(static_cast<u16>(checkRange(L, 1, 0, 0xFFFF, "GameEvents.on_hind_flag")));
            return 0;
        }

        int offHindFlag(lua_State *L) {
            requireGameReady(L, "GameEvents.off_hind_flag");
            dComIfGp_event_offHindFlag(static_cast<u16>(checkRange(L, 1, 0, 0xFFFF, "GameEvents.off_hind_flag")));
            return 0;
        }

        int setCullRate(lua_State *L) {
            requireGameReady(L, "GameEvents.set_cull_rate");
            dComIfGp_event_setCullRate(static_cast<f32>(luaL_checknumber(L, 1)));
            return 0;
        }

        int setGetItemNo(lua_State *L) {
            requireGameReady(L, "GameEvents.set_get_item_no");
            dComIfGp_event_setGtItm(static_cast<u8>(checkRange(L, 1, 0, 0xFF, "GameEvents.set_get_item_no")));
            return 0;
        }

        int setTalkPartner(lua_State *L) {
            requireGameReady(L, "GameEvents.set_talk_partner");
            dComIfGp_event_setTalkPartner(optActor(L, 1, "GameEvents.set_talk_partner"));
            return 0;
        }

        int setItemPartner(lua_State *L) {
            requireGameReady(L, "GameEvents.set_item_partner");
            dComIfGp_event_setItemPartner(optActor(L, 1, "GameEvents.set_item_partner"));
            return 0;
        }

        int setDoorPartner(lua_State *L) {
            requireGameReady(L, "GameEvents.set_door_partner");
            dComIfGp_event_setDoorPartner(optActor(L, 1, "GameEvents.set_door_partner"));
            return 0;
        }

        // order(type, prio, flags, hind_flags, request_actor, target_actor, event_id, map_tool_id) -> int
        int order(lua_State *L) {
            constexpr const char *what = "GameEvents.order";
            requireGameReady(L, what);
            const int type = checkRange(L, 1, 0, 0xFFFF, what);
            const int prio = checkRange(L, 2, 0, 0xFFFF, what);
            const int flags = checkRange(L, 3, 0, 0xFFFF, what);
            const int hind = checkRange(L, 4, 0, 0xFFFF, what);
            void *requester = optActor(L, 5, what);
            void *target = optActor(L, 6, what);
            const int eventId = checkRange(L, 7, -0x8000, 0x7FFF, what);
            const int mapToolId = checkRange(L, 8, 0, 0xFF, what);
            lua_pushinteger(L, dComIfGp_event_order(static_cast<u16>(type), static_cast<u16>(prio),
                                                    static_cast<u16>(flags), static_cast<u16>(hind), requester,
                                                    target, static_cast<s16>(eventId), static_cast<u8>(mapToolId)));
            return 1;
        }

        // compulsory(actor, event_name, hind_flag) -> bool
        int compulsory(lua_State *L) {
            constexpr const char *what = "GameEvents.compulsory";
            requireGameReady(L, what);
            void *actor = optActor(L, 1, what);
            const char *name = luaL_checkstring(L, 2);
            const int hind = checkRange(L, 3, 0, 0xFFFF, what);
            lua_pushboolean(L, dComIfGp_event_compulsory(actor, name, static_cast<u16>(hind)) ? 1 : 0);
            return 1;
        }

        int reset(lua_State *L) {
            requireGameReady(L, "GameEvents.reset");
            dComIfGp_event_reset();
            return 0;
        }

        int removeEvent(lua_State *L) {
            requireGameReady(L, "GameEvents.remove");
            dComIfGp_event_remove();
            return 0;
        }

        void setConstant(lua_State *L, const char *key, int value) {
            lua_pushinteger(L, value);
            lua_setfield(L, -2, key);
        }
    }

    int openCourageGameEvents(lua_State *L) {
        lua_createtable(L, 0, 36);

        // queries
        lua::setFunction(L, "running", running);
        lua::setFunction(L, "mode", mode);
        lua::setFunction(L, "state", state);
        lua::setFunction(L, "check_event_flag", checkEventFlag);
        lua::setFunction(L, "check_hind", checkHind);
        lua::setFunction(L, "get_talk_partner", getTalkPartner);
        lua::setFunction(L, "get_item_partner", getItemPartner);
        lua::setFunction(L, "get_door_partner", getDoorPartner);
        lua::setFunction(L, "get_pt1", getPt1);
        lua::setFunction(L, "get_pt2", getPt2);
        lua::setFunction(L, "get_cull_rate", getCullRate);
        lua::setFunction(L, "get_pre_item_no", getPreItemNo);
        lua::setFunction(L, "get_get_item_no", getGetItemNo);
        lua::setFunction(L, "move_approval", moveApproval);

        // mutators
        lua::setFunction(L, "on_event_flag", onEventFlag);
        lua::setFunction(L, "on_hind_flag", onHindFlag);
        lua::setFunction(L, "off_hind_flag", offHindFlag);
        lua::setFunction(L, "set_cull_rate", setCullRate);
        lua::setFunction(L, "set_get_item_no", setGetItemNo);
        lua::setFunction(L, "set_talk_partner", setTalkPartner);
        lua::setFunction(L, "set_item_partner", setItemPartner);
        lua::setFunction(L, "set_door_partner", setDoorPartner);
        lua::setFunction(L, "order", order);
        lua::setFunction(L, "compulsory", compulsory);
        lua::setFunction(L, "reset", reset);
        lua::setFunction(L, "removeEvent", removeEvent);

        // constants
        setConstant(L, "MODE_WAIT", dEvt_mode_WAIT_e);
        setConstant(L, "MODE_TALK", dEvt_mode_TALK_e);
        setConstant(L, "MODE_DEMO", dEvt_mode_DEMO_e);
        setConstant(L, "MODE_COMPULSORY", dEvt_mode_COMPULSORY_e);

        lua_setreadonly(L, -1, true);
        return 1;
    }
}
