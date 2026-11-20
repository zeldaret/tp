#include "cr/mod/game_api.hpp"

#include "cr/core/config/config.hpp"
#include "cr/mod/lua_util.hpp"

#include "d/d_com_inf_game.h"
#include "d/d_item.h"
#include "d/d_item_data.h"
#include "d/d_save.h"

#include <lua.h>
#include <lualib.h>

#include <iterator>

namespace cr::mod {
    namespace {
        constexpr int kDungeonClearBits[] = {0x37, 0x40, 0x4E, 0x109, 0x10A, 0x10B, 0x10C};
        constexpr int kItemCount = static_cast<int>(std::size(dItem_data::item_resource));
        constexpr int kStageSaveCount = dSv_save_c::STAGE_MAX;

        bool hasActiveSave() {
            return dComIfGs_getNoFile() == 0 && dComIfGs_getSaveStartTime() != 0;
        }

        void requireActiveSave(lua_State *L, const char *what) {
            requireGameReady(L, what);
            if (!hasActiveSave())
                luaL_error(L, "%s: no save file is loaded", what);
        }

        int checkInt(lua_State *L, int index, int minValue, int maxValue, const char *what) {
            const double value = luaL_checknumber(L, index);
            if (!(value >= minValue && value <= maxValue))
                luaL_error(L, "%s: value %g is out of range (%d..%d)", what, value, minValue, maxValue);
            return static_cast<int>(value);
        }

        int dungeonBit(lua_State *L) {
            const int level = luaL_checkinteger(L, 1);
            if (level < 0 || level >= static_cast<int>(std::size(kDungeonClearBits)))
                return -1;
            return kDungeonClearBits[level];
        }

        int saveHasActive(lua_State *L) {
            lua_pushboolean(L, hasActiveSave() ? 1 : 0);
            return 1;
        }

        int saveFileNo(lua_State *L) {
            lua_pushinteger(L, dComIfGs_getDataNum());
            return 1;
        }

        int saveFileName(lua_State *L) {
            const std::string &name = Config::paths.active_save.value;
            lua_pushlstring(L, name.data(), name.size());
            return 1;
        }

        int saveGetStage(lua_State *L) {
            requireActiveSave(L, "Save.get_stage");
            dComIfGs_getSave(checkInt(L, 1, 0, kStageSaveCount - 1, "Save.get_stage"));
            return 0;
        }

        int savePutStage(lua_State *L) {
            requireActiveSave(L, "Save.put_stage");
            dComIfGs_putSave(checkInt(L, 1, 0, kStageSaveCount - 1, "Save.put_stage"));
            return 0;
        }

        int saveEventBits(lua_State *L) {
            void *bits = dComIfGs_getPEventBit();
            if (bits)
                lua_pushlightuserdata(L, bits);
            else
                lua_pushnil(L);
            return 1;
        }

        int saveGrantItem(lua_State *L) {
            requireActiveSave(L, "Save.grant_item");
            execItemGet(static_cast<u8>(checkInt(L, 1, 0, 0xFF, "Save.grant_item")));
            return 0;
        }

        int saveIsEventBit(lua_State *L) {
            const u16 flag = static_cast<u16>(checkInt(L, 1, 0, 0xFFFF, "Save.is_event_bit"));
            lua_pushboolean(L, dComIfGs_isEventBit(flag) ? 1 : 0);
            return 1;
        }

        int saveSetEventBit(lua_State *L) {
            requireActiveSave(L, "Save.set_event_bit");
            dComIfGs_onEventBit(static_cast<u16>(checkInt(L, 1, 0, 0xFFFF, "Save.set_event_bit")));
            return 0;
        }

        int saveClearEventBit(lua_State *L) {
            requireActiveSave(L, "Save.clear_event_bit");
            dComIfGs_offEventBit(static_cast<u16>(checkInt(L, 1, 0, 0xFFFF, "Save.clear_event_bit")));
            return 0;
        }

        int saveIsDungeonBossCleared(lua_State *L) {
            const int bit = dungeonBit(L);
            lua_pushboolean(L, bit > 0 && dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[bit]) ? 1 : 0);
            return 1;
        }

        int saveClearDungeonBossCleared(lua_State *L) {
            requireActiveSave(L, "Save.clear_dungeon_boss_cleared");
            const int bit = dungeonBit(L);
            if (bit > 0)
                dComIfGs_offEventBit(dSv_event_flag_c::saveBitLabels[bit]);
            return 0;
        }

        int saveEquipClothes(lua_State *L) {
            requireActiveSave(L, "Save.equip_clothes");
            dComIfGs_setSelectEquipClothes(static_cast<u8>(checkInt(L, 1, 0, 0xFF, "Save.equip_clothes")));
            return 0;
        }

        int saveEquipShield(lua_State *L) {
            requireActiveSave(L, "Save.equip_shield");
            dComIfGs_setSelectEquipShield(static_cast<u8>(checkInt(L, 1, 0, 0xFF, "Save.equip_shield")));
            return 0;
        }

        int saveSetTransformLevel(lua_State *L) {
            requireActiveSave(L, "Save.set_transform_level");
            dComIfGs_onTransformLV(checkInt(L, 1, 0, 7, "Save.set_transform_level"));
            return 0;
        }

        void setNumberField(lua_State *L, const char *key, int value) {
            lua_pushinteger(L, value);
            lua_setfield(L, -2, key);
        }

        int saveItemResource(lua_State *L) {
            const int item = luaL_checkinteger(L, 1);
            if (item < 0 || item >= kItemCount) {
                lua_pushnil(L);
                return 1;
            }
            const dItem_itemResource &resource = dItem_data::item_resource[item];
            if (!resource.mArcName) {
                lua_pushnil(L);
                return 1;
            }
            const u8 index = static_cast<u8>(item);
            lua_createtable(L, 0, 8);
            lua_pushstring(L, resource.mArcName);
            lua_setfield(L, -2, "arc");
            setNumberField(L, "bmd", resource.mBmdName);
            setNumberField(L, "btk", resource.mBtkName);
            setNumberField(L, "bpk", dItem_data::getBpkName(index));
            setNumberField(L, "bck", resource.mBckName);
            setNumberField(L, "bxa", dItem_data::getBxaName(index));
            setNumberField(L, "brk", resource.mBrkName);
            setNumberField(L, "btp", resource.mBtpName);
            return 1;
        }
    }

    int openCourageSave(lua_State *L) {
        lua_createtable(L, 0, 18);
        lua::setFunction(L, "has_active_save", saveHasActive);
        lua::setFunction(L, "file_no", saveFileNo);
        lua::setFunction(L, "file_name", saveFileName);
        lua::setFunction(L, "get_stage", saveGetStage);
        lua::setFunction(L, "put_stage", savePutStage);
        lua::setFunction(L, "event_bits", saveEventBits);
        lua::setFunction(L, "grant_item", saveGrantItem);
        lua::setFunction(L, "is_event_bit", saveIsEventBit);
        lua::setFunction(L, "set_event_bit", saveSetEventBit);
        lua::setFunction(L, "clear_event_bit", saveClearEventBit);
        lua::setFunction(L, "is_dungeon_boss_cleared", saveIsDungeonBossCleared);
        lua::setFunction(L, "clear_dungeon_boss_cleared", saveClearDungeonBossCleared);
        lua::setFunction(L, "equip_clothes", saveEquipClothes);
        lua::setFunction(L, "equip_shield", saveEquipShield);
        lua::setFunction(L, "set_transform_level", saveSetTransformLevel);
        lua::setFunction(L, "item_resource", saveItemResource);
        lua_setreadonly(L, -1, true);
        return 1;
    }
}
