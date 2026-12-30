#include "cr/mod/api/j2d.hpp"
#include "cr/mod/bmg.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/running_mod.hpp"
#include "cr/utility/log.hpp"
#include "d/d_com_inf_game.h"
#include "d/actor/d_a_player.h"
#include "d/d_demo.h"
#include "d/d_map.h"
#include "d/d_map_path_dmap.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_map.h"
#include "d/d_msg_class.h"
#include "d/d_msg_object.h"
#include "d/d_stage.h"
#include "JSystem/JMessage/control.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

CR_FILENAME_LOGGER();

#include "prelude_courage_j2d_inc.h"

namespace cr::mod::api {
namespace {

constexpr u8 kArchiveAny = 0xFF;

struct BmgEntry {
    std::string text;
    std::string modId;
};

std::unordered_map<u32, BmgEntry> g_overrides;
std::unordered_map<u32, BmgEntry> g_flowOverrides;
std::unordered_map<u32, BmgEntry> g_archiveOverrides;
std::unordered_map<u64, BmgEntry> g_flowNodeOverrides;

bool g_debug = false;

thread_local u32 t_pendingMsgId = 0;
thread_local u32 t_pendingRevoArg = 0;
thread_local u32 t_pendingFlowId = 0;
thread_local u16 t_pendingInfIndex = 0;
thread_local JMessage::TControl* t_activeCtrl = nullptr;
thread_local u8 t_activeShopItem = 0xFF;
thread_local std::string t_activeOverrideText;

lua_State* s_bridgeL = nullptr;
std::string s_shopModId;
int s_refOnSlots = LUA_NOREF;
int s_refTryFlow = LUA_NOREF;
int s_refShouldSkipBottle = LUA_NOREF;

u64 flowNodeKey(u32 flowId, u16 infIndex) {
    return (static_cast<u64>(flowId) << 16) | infIndex;
}

u32 archiveKey(u8 archive, u32 msgId) {
    return (static_cast<u32>(archive) << 24) | (msgId & 0xFFFFFF);
}

u8 currentBmgArchive() {
    dMsgObject_c* msgObj = dMsgObject_getMsgObjectClass();
    if (msgObj != nullptr) {
        const s16 flowNo = msgObj->getNowTalkFlowNoLocal();
        if (flowNo >= 3000) return 0;
    }
    dStage_stageDt_c* stage = dComIfGp_getStage();
    if (stage == nullptr) return 0;
    stage_stag_info_class* stagInfo = stage->getStagInfo();
    if (stagInfo == nullptr) return 0;
    return static_cast<u8>(dStage_stagInfo_GetMsgGroup(stagInfo));
}

bool hasAnyOverrides() {
    return !g_overrides.empty() || !g_flowOverrides.empty() || !g_flowNodeOverrides.empty() ||
           !g_archiveOverrides.empty();
}

const std::string* lookupFlowOverride(u32 flowId, u32* matchedKeyOut) {
    if (flowId == 0) return nullptr;
    auto nodeIt = g_flowNodeOverrides.find(flowNodeKey(flowId, t_pendingInfIndex));
    if (nodeIt != g_flowNodeOverrides.end()) {
        if (matchedKeyOut) *matchedKeyOut = flowId;
        return &nodeIt->second.text;
    }
    auto flowIt = g_flowOverrides.find(flowId);
    if (flowIt != g_flowOverrides.end()) {
        if (matchedKeyOut) *matchedKeyOut = flowId;
        return &flowIt->second.text;
    }
    return nullptr;
}

void syncFlowContext(u32 msgId, u32 revoArg) {
    if (t_pendingFlowId == 0) {
        dMsgObject_c* msgObj = dMsgObject_getMsgObjectClass();
        if (msgObj != nullptr) {
            const s16 talkFlow = msgObj->getNowTalkFlowNoLocal();
            if (talkFlow > 0) t_pendingFlowId = static_cast<u32>(talkFlow);
        }
    }
    if (t_pendingFlowId == 0 && revoArg != 0) {
        t_pendingFlowId = revoArg;
    }
    if (t_pendingFlowId == 0 && msgId != 0 && g_flowOverrides.find(msgId) != g_flowOverrides.end()) {
        t_pendingFlowId = msgId;
    }
}

const std::string* lookupOverrideText(u32 msgId, u32 revoArg, u32* matchedKeyOut = nullptr) {
    syncFlowContext(msgId, revoArg);
    if (const std::string* routed = lookupFlowOverride(t_pendingFlowId, matchedKeyOut)) return routed;
    if (const std::string* routed = lookupFlowOverride(revoArg, matchedKeyOut)) return routed;
    if (msgId != t_pendingFlowId && msgId != revoArg) {
        if (const std::string* routed = lookupFlowOverride(msgId, matchedKeyOut)) return routed;
    }

    const u8 archive = currentBmgArchive();
    if (t_pendingMsgId != 0) {
        auto it = g_archiveOverrides.find(archiveKey(archive, t_pendingMsgId));
        if (it != g_archiveOverrides.end()) {
            if (matchedKeyOut) *matchedKeyOut = t_pendingMsgId;
            return &it->second.text;
        }
        it = g_archiveOverrides.find(archiveKey(kArchiveAny, t_pendingMsgId));
        if (it != g_archiveOverrides.end()) {
            if (matchedKeyOut) *matchedKeyOut = t_pendingMsgId;
            return &it->second.text;
        }
    }
    return nullptr;
}

bool isTpColorTag(const char* text, size_t index, size_t len) {
    return index + 5 < len && static_cast<unsigned char>(text[index]) == 0x1A &&
           static_cast<unsigned char>(text[index + 1]) == 0x06 &&
           static_cast<unsigned char>(text[index + 2]) == 0xFF &&
           static_cast<unsigned char>(text[index + 3]) == 0x00 &&
           static_cast<unsigned char>(text[index + 4]) == 0x00;
}

std::string expandTpColorTagsForJ2d(const char* text, size_t len) {
    if (!text || len == 0) return {};
    std::string out;
    out.reserve(len + 32);

    for (size_t i = 0; i < len; ++i) {
        if (isTpColorTag(text, i, len)) {
            const u8 colorNo = static_cast<u8>(text[i + 5]);
            char buffer[40];
            std::snprintf(buffer, sizeof(buffer), "\x1b" "CC[%08x]" "\x1b" "GC[%08x]",
                          bmg::fontColor(colorNo), bmg::fontColor(colorNo));
            out += buffer;
            i += 5;
            continue;
        }
        out.push_back(text[i]);
    }
    return out;
}

void refreshProcessors(JMessage::TControl* ctrl, const char* text) {
    if (!ctrl || !text || !ctrl->pResourceCache_) return;
    if (ctrl->pSequenceProcessor_) {
        ctrl->pSequenceProcessor_->setBegin_messageEntryText(ctrl->pResourceCache_, ctrl->pEntry_, text);
    }
    if (ctrl->pRenderingProcessor_) {
        ctrl->pRenderingProcessor_->setBegin_messageEntryText(ctrl->pResourceCache_, ctrl->pEntry_, text);
    }
}

bool applyStoredText(JMessage::TControl* ctrl, const std::string& text) {
    if (!ctrl) return false;
    t_activeOverrideText = text;
    const char* stored = t_activeOverrideText.c_str();
    ctrl->pMessageText_begin_ = stored;
    ctrl->pszText_update_current_ = stored;
    ctrl->pMessageText_current_ = stored;
    refreshProcessors(ctrl, stored);
    return true;
}

bool applyOverride(JMessage::TControl* ctrl, u32 key) {
    if (!ctrl) return false;
    auto it = g_overrides.find(key);
    if (it == g_overrides.end()) return false;
    return applyStoredText(ctrl, it->second.text);
}

bool applyAllKeys(JMessage::TControl* ctrl) {
    if (!ctrl) return false;
    const u32 pending = t_pendingMsgId;
    const u32 code = (static_cast<u32>(ctrl->uMessageGroupID_) << 16) | ctrl->uMessageID_;

    u32 matchedKey = 0;
    if (const std::string* routed = lookupOverrideText(pending, t_pendingRevoArg, &matchedKey)) {
        applyStoredText(ctrl, *routed);
        return true;
    }
    if (pending != 0 && applyOverride(ctrl, pending)) {
        matchedKey = pending;
    } else if (applyOverride(ctrl, code)) {
        matchedKey = code;
    } else if (applyOverride(ctrl, ctrl->uMessageID_)) {
        matchedKey = ctrl->uMessageID_;
    }
    return matchedKey != 0;
}

bool applyOverrideToBuffer(u32 key, char* out, size_t outCap) {
    if (!out || outCap == 0) return false;
    auto it = g_overrides.find(key);
    if (it == g_overrides.end()) return false;
    const std::string expanded = expandTpColorTagsForJ2d(it->second.text.data(), it->second.text.size());
    const size_t maxCopy = outCap - 1;
    if (!expanded.empty()) {
        const size_t copyLen = std::min(expanded.size(), maxCopy);
        std::memcpy(out, expanded.data(), copyLen);
        out[copyLen] = '\0';
    } else {
        out[0] = '\0';
    }
    return true;
}

static int l_msgh(lua_State* L) {
    const char* msg = lua_tostring(L, 1);
    luaL_traceback(L, L, msg, 1);
    return 1;
}

bool pcallRef(lua_State* L, int ref, int nargs, int nresults, int restoreTop) {
    if (!L || ref == LUA_NOREF) return false;
    const int argBase = lua_gettop(L) - nargs + 1;
    lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
    lua_insert(L, argBase);
    lua_pushcfunction(L, l_msgh, "msgh");
    lua_insert(L, argBase);
    const int errfunc = argBase;
    running::RunScope running(s_shopModId);
    const int status = lua_pcall(L, nargs, nresults, errfunc);
    if (status != LUA_OK) {
        LOG_ERROR("[bmg] shop lua error: {}", lua_tostring(L, -1));
        lua_settop(L, restoreTop);
        return false;
    }
    return true;
}

bool tryShopFlow(u8 activeItem, u32 msgId, JMessage::TControl* ctrl) {
    if (activeItem == 0xFF || msgId == 0 || s_refTryFlow == LUA_NOREF || !s_bridgeL) {
        return false;
    }
    lua_State* L = s_bridgeL;
    const int restoreTop = lua_gettop(L);
    lua_pushinteger(L, activeItem);
    lua_pushinteger(L, msgId);
    if (!pcallRef(L, s_refTryFlow, 2, 1, restoreTop)) {
        return false;
    }
    bool handled = false;
    if (lua_type(L, -1) == LUA_TSTRING) {
        size_t len = 0;
        const char* text = lua_tolstring(L, -1, &len);
        if (text && len > 0 && ctrl) {
            applyStoredText(ctrl, std::string(text, len));
            handled = true;
        }
    }
    lua_settop(L, restoreTop);
    return handled;
}

} // namespace

J2DManager &J2DManager::instance() {
    static J2DManager s_instance;
    return s_instance;
}

void J2DManager::clear() {
    g_overrides.clear();
    g_flowOverrides.clear();
    g_archiveOverrides.clear();
    g_flowNodeOverrides.clear();
    t_pendingMsgId = 0;
    t_pendingRevoArg = 0;
    t_pendingFlowId = 0;
    t_pendingInfIndex = 0;
    t_activeShopItem = 0xFF;
}

void J2DManager::setOverride(u32 msgId, const char *text, size_t len) {
    if (!text || len == 0) {
        g_overrides.erase(msgId);
        if (msgId >= 0x0100 && msgId <= 0x2000 && !(msgId >= 0x0456 && msgId <= 0x0457)) {
            g_overrides.erase(msgId + 0x141B);
        }
        if (msgId >= 0x0456 && msgId <= 0x0457) {
            g_overrides.erase(msgId + 0x1AEF);
        }
        return;
    }
    BmgEntry entry{std::string(text, len), std::string(activeModId())};
    g_overrides[msgId] = entry;
    if (msgId >= 0x0100 && msgId <= 0x2000 && !(msgId >= 0x0456 && msgId <= 0x0457)) {
        g_overrides[msgId + 0x141B] = entry;
    }
    if (msgId >= 0x0456 && msgId <= 0x0457) {
        g_overrides[msgId + 0x1AEF] = entry;
    }
}

void J2DManager::setFlowOverride(u32 flowId, const char *text, size_t len) {
    if (!text || len == 0) {
        g_flowOverrides.erase(flowId);
        g_overrides.erase(flowId);
        return;
    }
    BmgEntry entry{std::string(text, len), std::string(activeModId())};
    g_flowOverrides[flowId] = entry;
    g_overrides[flowId] = entry;
}

void J2DManager::setArchiveOverride(u8 archive, u32 msgId, const char *text, size_t len) {
    const u32 key = archiveKey(archive, msgId);
    if (!text || len == 0) {
        g_archiveOverrides.erase(key);
        return;
    }
    g_archiveOverrides[key] = BmgEntry{std::string(text, len), std::string(activeModId())};
}

void J2DManager::setFlowNodeOverride(u32 flowId, u16 infIndex, const char *text, size_t len) {
    const u64 key = flowNodeKey(flowId, infIndex);
    if (!text || len == 0) {
        g_flowNodeOverrides.erase(key);
        return;
    }
    g_flowNodeOverrides[key] = BmgEntry{std::string(text, len), std::string(activeModId())};
}

bool J2DManager::hasOverride(u32 msgId) const {
    return g_overrides.find(msgId) != g_overrides.end();
}

u32 J2DManager::overrideCount() const {
    return static_cast<u32>(g_overrides.size() + g_flowOverrides.size() +
                            g_archiveOverrides.size() + g_flowNodeOverrides.size());
}

void J2DManager::setDebug(bool enabled) {
    g_debug = enabled;
}

bool J2DManager::getDebug() const {
    return g_debug;
}

void J2DManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    std::erase_if(g_overrides, [modId](const auto& pair) { return pair.second.modId == modId; });
    std::erase_if(g_flowOverrides, [modId](const auto& pair) { return pair.second.modId == modId; });
    std::erase_if(g_archiveOverrides, [modId](const auto& pair) { return pair.second.modId == modId; });
    std::erase_if(g_flowNodeOverrides, [modId](const auto& pair) { return pair.second.modId == modId; });
}

void J2DManager::onSetMessageIndex(void *msgObjPtr, u32 msgId, u32 revoArg, int setCtrl) {
    if (!msgObjPtr) return;
    auto* msgObj = static_cast<dMsgObject_c*>(msgObjPtr);
    t_pendingMsgId = msgId;
    t_pendingRevoArg = revoArg;
    if (msgObj->mpCtrl) {
        t_activeCtrl = static_cast<JMessage::TControl*>(msgObj->mpCtrl);
    }
    if (setCtrl && t_activeCtrl) {
        if (tryShopFlow(t_activeShopItem, msgId, t_activeCtrl)) return;
        if (!hasAnyOverrides()) return;
        syncFlowContext(msgId, revoArg);
        if (const std::string* routed = lookupOverrideText(msgId, revoArg)) {
            applyStoredText(t_activeCtrl, *routed);
            return;
        }
        applyOverride(t_activeCtrl, msgId);
        if (revoArg != msgId) {
            applyOverride(t_activeCtrl, revoArg);
        }
        applyAllKeys(t_activeCtrl);
    }
}

void J2DManager::onSetMessageID(void *ctrlPtr, u32 msgId) {
    if (!ctrlPtr) return;
    auto* ctrl = static_cast<JMessage::TControl*>(ctrlPtr);
    t_pendingMsgId = msgId;
    t_activeCtrl = ctrl;
    if (tryShopFlow(t_activeShopItem, msgId, ctrl)) return;
    if (!hasAnyOverrides()) return;
    syncFlowContext(msgId, t_pendingRevoArg);
    if (const std::string* routed = lookupOverrideText(msgId, t_pendingRevoArg)) {
        applyStoredText(ctrl, *routed);
        return;
    }
    applyOverride(ctrl, msgId);
    applyAllKeys(ctrl);
}

void J2DManager::onSetMessageCode(void *ctrlPtr, u16 groupId, u16 messageIndex) {
    if (!ctrlPtr) return;
    auto* ctrl = static_cast<JMessage::TControl*>(ctrlPtr);
    onSetMessageID(ctrl, messageIndex);
    onSetMessageID(ctrl, (static_cast<u32>(groupId) << 16) | messageIndex);
}

void J2DManager::onGetString(u32 stringId, char *out, size_t outCap) {
    applyOverrideToBuffer(stringId, out, outCap);
}

void J2DManager::onFlowMessage(u32 flowId, u16 infIndex, u32 msgId) {
    t_pendingFlowId = flowId;
    t_pendingInfIndex = infIndex;
    t_pendingMsgId = msgId;
}

void J2DManager::onShopSlotsReady(const u8 *itemNos, const u16 *msgIndices, u8 count) {
    if (!itemNos || !msgIndices || count == 0 || s_refOnSlots == LUA_NOREF || !s_bridgeL) {
        return;
    }
    lua_State* L = s_bridgeL;
    const int restoreTop = lua_gettop(L);
    lua_createtable(L, count, 0);
    for (u8 i = 0; i < count; ++i) {
        lua_createtable(L, 0, 2);
        lua_pushinteger(L, itemNos[i]);
        lua_setfield(L, -2, "item");
        lua_pushinteger(L, msgIndices[i]);
        lua_setfield(L, -2, "msg");
        lua_rawseti(L, -2, i + 1);
    }
    pcallRef(L, s_refOnSlots, 1, 0, restoreTop);
    lua_settop(L, restoreTop);
}

void J2DManager::setActiveShopItem(u8 vanillaItem) {
    t_activeShopItem = vanillaItem;
}

void J2DManager::clearActiveShopItem() {
    t_activeShopItem = 0xFF;
}

u8 J2DManager::getActiveShopItem() const {
    return t_activeShopItem;
}

void J2DManager::bindShopHandlers(lua_State *L) {
    if (!L) return;
    s_bridgeL = L;
    s_shopModId = activeModId();
    luaL_checktype(L, 1, LUA_TTABLE);

    if (s_refOnSlots != LUA_NOREF) {
        lua_unref(L, s_refOnSlots);
        s_refOnSlots = LUA_NOREF;
    }
    if (s_refTryFlow != LUA_NOREF) {
        lua_unref(L, s_refTryFlow);
        s_refTryFlow = LUA_NOREF;
    }
    if (s_refShouldSkipBottle != LUA_NOREF) {
        lua_unref(L, s_refShouldSkipBottle);
        s_refShouldSkipBottle = LUA_NOREF;
    }

    lua_getfield(L, 1, "onSlots");
    if (lua_isfunction(L, -1)) s_refOnSlots = lua_ref(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "tryFlow");
    if (lua_isfunction(L, -1)) s_refTryFlow = lua_ref(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "shouldSkipBottleCheck");
    if (lua_isfunction(L, -1)) s_refShouldSkipBottle = lua_ref(L, -1);
    lua_pop(L, 1);
}

bool J2DManager::shouldSkipBottleCheck(u8 itemNo) {
    if (itemNo == 0xFF || s_refShouldSkipBottle == LUA_NOREF || !s_bridgeL) return false;
    lua_State* L = s_bridgeL;
    const int restoreTop = lua_gettop(L);
    lua_pushinteger(L, itemNo);
    if (!pcallRef(L, s_refShouldSkipBottle, 1, 1, restoreTop)) return false;
    const bool skip = lua_toboolean(L, -1) != 0;
    lua_settop(L, restoreTop);
    return skip;
}

int openCourageJ2d(lua_State *L) {
    if (!lua::loadSharedModule(L, "Courage.J2D", courage_j2d_luau, courage_j2d_luau_len) ||
        !lua_isfunction(L, -1)) {
        luaL_error(L, "Courage.J2D: failed to load module");
    }

    lua_createtable(L, 0, 14);

    lua::setFunction(L, "clear", [](lua_State* s) -> int {
        J2DManager::instance().clear();
        return 0;
    });

    lua::setFunction(L, "set", [](lua_State* s) -> int {
        u32 id = static_cast<u32>(luaL_checkinteger(s, 1));
        size_t len = 0;
        const char* text = luaL_checklstring(s, 2, &len);
        J2DManager::instance().setOverride(id, text, len);
        return 0;
    });

    lua::setFunction(L, "setFlow", [](lua_State* s) -> int {
        u32 flowId = static_cast<u32>(luaL_checkinteger(s, 1));
        size_t len = 0;
        const char* text = luaL_checklstring(s, 2, &len);
        J2DManager::instance().setFlowOverride(flowId, text, len);
        return 0;
    });

    lua::setFunction(L, "setArchive", [](lua_State* s) -> int {
        u8 archive = static_cast<u8>(luaL_checkinteger(s, 1));
        u32 msgId = static_cast<u32>(luaL_checkinteger(s, 2));
        size_t len = 0;
        const char* text = luaL_checklstring(s, 3, &len);
        J2DManager::instance().setArchiveOverride(archive, msgId, text, len);
        return 0;
    });

    lua::setFunction(L, "setFlowNode", [](lua_State* s) -> int {
        u32 flowId = static_cast<u32>(luaL_checkinteger(s, 1));
        u16 infIndex = static_cast<u16>(luaL_checkinteger(s, 2));
        size_t len = 0;
        const char* text = luaL_checklstring(s, 3, &len);
        J2DManager::instance().setFlowNodeOverride(flowId, infIndex, text, len);
        return 0;
    });

    lua::setFunction(L, "setDebug", [](lua_State* s) -> int {
        J2DManager::instance().setDebug(lua_toboolean(s, 1) != 0);
        return 0;
    });

    lua::setFunction(L, "bindShop", [](lua_State* s) -> int {
        J2DManager::instance().bindShopHandlers(s);
        return 0;
    });

    lua::setFunction(L, "mapSetMinimapVisible", [](lua_State* s) -> int {
        bool visible = lua_toboolean(s, 1) != 0;
        LOG_INFO("J2D.map.setVisible: {}", visible);
        J2DManager::instance().setMinimapVisible(visible);
        return 0;
    });

    lua::setFunction(L, "mapIsMinimapVisible", [](lua_State* s) -> int {
        lua_pushboolean(s, J2DManager::instance().isMinimapVisible());
        return 1;
    });

    lua::setFunction(L, "mapIsShown", [](lua_State* s) -> int {
        dMeterMap_c* meterMap = dMeter2Info_getMeterMapClass();
        bool shown = false;
        if (meterMap) {
            shown = meterMap->isDispPosInsideFlg() && dComIfGp_checkMapShow();
        } else {
            shown = dComIfGp_checkMapShow();
        }
        lua_pushboolean(s, shown);
        return 1;
    });

    lua::setFunction(L, "mapGetPlayerPos", [](lua_State* s) -> int {
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        if (!player) {
            player = daPy_getPlayerActorClass();
        }

        Vec pos = {0.0f, 0.0f, 0.0f};
        s16 angle = 0;

        if (player) {
            pos = player->current.pos;
            angle = player->shape_angle.y;
        }

        s32 stayNo = dComIfGp_roomControl_getStayNo();
        if (stayNo >= 0 && stayNo < 64) {
            dStage_FileList2_dt_c* fl = dStage_roomControl_c::getFileList2(stayNo);
            if (fl && reinterpret_cast<uintptr_t>(fl) > 0x1000) {
                pos = dMapInfo_n::getMapPlayerPos();
                angle = dMapInfo_n::getMapPlayerAngleY();
            }
        }

        lua_createtable(s, 0, 4);
        lua_pushnumber(s, pos.x);
        lua_setfield(s, -2, "x");
        lua_pushnumber(s, pos.y);
        lua_setfield(s, -2, "y");
        lua_pushnumber(s, pos.z);
        lua_setfield(s, -2, "z");
        lua_pushnumber(s, static_cast<double>(angle) * (360.0 / 65536.0));
        lua_setfield(s, -2, "angle");
        return 1;
    });

    lua::setFunction(L, "mapGetMinimapBounds", [](lua_State* s) -> int {
        dMeterMap_c* meterMap = dMeter2Info_getMeterMapClass();
        if (!meterMap) {
            lua_pushnil(s);
            return 1;
        }
        lua_createtable(s, 0, 5);
        lua_pushnumber(s, meterMap->getDrawPosX());
        lua_setfield(s, -2, "x");
        lua_pushnumber(s, meterMap->getDrawPosY());
        lua_setfield(s, -2, "y");
        lua_pushnumber(s, meterMap->getSizeW());
        lua_setfield(s, -2, "w");
        lua_pushnumber(s, meterMap->getSizeH());
        lua_setfield(s, -2, "h");
        lua_pushinteger(s, meterMap->getMapAlpha());
        lua_setfield(s, -2, "alpha");
        return 1;
    });

    lua::setFunction(L, "mapGetStageInfo", [](lua_State* s) -> int {
        int roomNo = -1;
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        if (!player) {
            player = daPy_getPlayerActorClass();
        }
        if (player) {
            roomNo = player->current.roomNo;
        }
        if (roomNo < 0) {
            roomNo = dMapInfo_c::mNowStayRoomNo;
        }
        if (roomNo < 0) {
            roomNo = dComIfGp_roomControl_getStayNo();
        }
        lua_createtable(s, 0, 4);
        lua_pushinteger(s, roomNo);
        lua_setfield(s, -2, "roomNo");
        s8 floorNo = 0;
        bool floorDecided = dMapInfo_c::getNowStayFloorNoDecisionFlg() != 0;
        if (floorDecided) {
            floorNo = dMapInfo_c::getNowStayFloorNo();
        }
        lua_pushinteger(s, floorNo);
        lua_setfield(s, -2, "floorNo");
        lua_pushboolean(s, floorDecided);
        lua_setfield(s, -2, "floorDecided");
        dMeterMap_c* meterMap = dMeter2Info_getMeterMapClass();
        if (meterMap && meterMap->getMapPointer()) {
            lua_pushnumber(s, meterMap->getMapPointer()->getCenterX());
            lua_setfield(s, -2, "centerX");
            lua_pushnumber(s, meterMap->getMapPointer()->getCenterZ());
            lua_setfield(s, -2, "centerZ");
        }
        return 1;
    });

    lua::setFunction(L, "mapIsVisitedRoom", [](lua_State* s) -> int {
        int roomNo = static_cast<int>(luaL_checkinteger(s, 1));
        lua_pushboolean(s, dMapInfo_n::isVisitedRoom(roomNo));
        return 1;
    });

    lua::setFunction(L, "mapGetRoomData", [](lua_State* s) -> int {
        const int reqRoom = static_cast<int>(luaL_checkinteger(s, 1));
        if (reqRoom < 0 || reqRoom >= 64) {
            lua_pushnil(s);
            return 1;
        }

        dDrawPath_c::room_class* room = nullptr;
        if (dMpath_c::mLayerList != nullptr) {
            room = dMpath_c::getRoomPointer(0, reqRoom);
            if (room == nullptr) {
                room = dMpath_c::getRoomPointer(1, reqRoom);
            }
        }

        if (room == nullptr || !room->mpFloor || !room->mpFloatData) {
            lua_pushnil(s);
            return 1;
        }

        float minX = 1e9f, maxX = -1e9f;
        float minZ = 1e9f, maxZ = -1e9f;

        dStage_FileList2_dt_c* fileList = dStage_roomControl_c::getFileList2(reqRoom);
        const float rotRad = (fileList != nullptr) ? (static_cast<float>(fileList->field_0x1c) * (3.14159265358979323846f / 32768.0f)) : 0.0f;
        const float cosR = std::cos(rotRad);
        const float sinR = std::sin(rotRad);
        const float offX = (fileList != nullptr) ? fileList->field_0x14 : 0.0f;
        const float offZ = (fileList != nullptr) ? fileList->field_0x18 : 0.0f;

        auto transformPt = [&](float x, float z, float& outX, float& outZ) {
            outX = x * cosR - z * sinR + offX;
            outZ = x * sinR + z * cosR + offZ;
            if (outX < minX) minX = outX;
            if (outX > maxX) maxX = outX;
            if (outZ < minZ) minZ = outZ;
            if (outZ > maxZ) maxZ = outZ;
        };

        lua_createtable(s, 0, 5);

        lua_newtable(s);
        int polyIndex = 1;

        lua_newtable(s);
        int lineIndex = 1;

        const f32* floatData = room->mpFloatData.get();
        dDrawPath_c::floor_class* floor = room->mpFloor.get();

        for (int f = 0; f < room->mFloorNum && floor != nullptr; ++f, ++floor) {
            const s8 floorNo = floor->mFloorNo;
            dDrawPath_c::group_class* group = floor->mpGroup.get();
            for (int g = 0; g < floor->mGroupNum && group != nullptr; ++g, ++group) {
                dDrawPath_c::poly_class* poly = group->mpPoly.get();
                for (int p = 0; p < group->mPolyNum && poly != nullptr; ++p, ++poly) {
                    if (poly->mDataNum < 3 || !poly->mpData) continue;
                    const u16* idxData = poly->mpData.get();

                    lua_createtable(s, 0, 3);
                    lua_pushinteger(s, poly->field_0x0);
                    lua_setfield(s, -2, "drawType");
                    lua_pushinteger(s, floorNo);
                    lua_setfield(s, -2, "floorNo");

                    lua_createtable(s, poly->mDataNum, 0);
                    for (int k = 0; k < poly->mDataNum; ++k) {
                        const u16 vIdx = idxData[k];
                        const float vx = floatData[vIdx * 2 + 0];
                        const float vz = floatData[vIdx * 2 + 1];
                        float tx = 0.0f, tz = 0.0f;
                        transformPt(vx, vz, tx, tz);

                        lua_createtable(s, 0, 2);
                        lua_pushnumber(s, tx);
                        lua_setfield(s, -2, "x");
                        lua_pushnumber(s, tz);
                        lua_setfield(s, -2, "z");
                        lua_rawseti(s, -2, k + 1);
                    }
                    lua_setfield(s, -2, "pts");

                    lua_rawseti(s, -3, polyIndex++);
                }

                dDrawPath_c::line_class* line = group->mpLine.get();
                for (int l = 0; l < group->mLineNum && line != nullptr; ++l, ++line) {
                    if (line->mDataNum < 2 || !line->mpData) continue;
                    const u16* idxData = line->mpData.get();

                    lua_createtable(s, 0, 4);
                    lua_pushinteger(s, line->field_0x0);
                    lua_setfield(s, -2, "drawType");
                    lua_pushinteger(s, line->field_0x1);
                    lua_setfield(s, -2, "width");
                    lua_pushinteger(s, floorNo);
                    lua_setfield(s, -2, "floorNo");

                    lua_createtable(s, line->mDataNum, 0);
                    for (int k = 0; k < line->mDataNum; ++k) {
                        const u16 vIdx = idxData[k];
                        const float vx = floatData[vIdx * 2 + 0];
                        const float vz = floatData[vIdx * 2 + 1];
                        float tx = 0.0f, tz = 0.0f;
                        transformPt(vx, vz, tx, tz);

                        lua_createtable(s, 0, 2);
                        lua_pushnumber(s, tx);
                        lua_setfield(s, -2, "x");
                        lua_pushnumber(s, tz);
                        lua_setfield(s, -2, "z");
                        lua_rawseti(s, -2, k + 1);
                    }
                    lua_setfield(s, -2, "pts");

                    lua_rawseti(s, -3, lineIndex++);
                }
            }
        }

        lua_setfield(s, -3, "lines");
        lua_setfield(s, -2, "polys");

        lua_newtable(s);
        int doorIndex = 1;
        dStage_roomDt_c* roomDt = dComIfGp_roomControl_getStatusRoomDt(reqRoom);
        stage_tgsc_class* doorList = (roomDt != nullptr) ? roomDt->getDoor() : nullptr;
        if (doorList == nullptr && dComIfGp_getStage() != nullptr) {
            doorList = dComIfGp_getStage()->getDoor();
        }
        if (doorList != nullptr && doorList->m_entries) {
            for (int i = 0; i < doorList->num; ++i) {
                stage_tgsc_data_class* entry = &doorList->m_entries[i];
                float dx = entry->base.position.x;
                float dz = entry->base.position.z;
                float tx = dx, tz = dz;
                if (roomDt != nullptr && doorList == roomDt->getDoor()) {
                    transformPt(dx, dz, tx, tz);
                }
                const float doorAngle = static_cast<float>(entry->base.angle.y) * (3.14159265358979323846f / 32768.0f) + rotRad;

                lua_createtable(s, 0, 3);
                lua_pushnumber(s, tx);
                lua_setfield(s, -2, "x");
                lua_pushnumber(s, tz);
                lua_setfield(s, -2, "z");
                lua_pushnumber(s, doorAngle);
                lua_setfield(s, -2, "angle");
                lua_rawseti(s, -2, doorIndex++);
            }
        }
        lua_setfield(s, -2, "doors");

        if (minX > maxX || minZ > maxZ) {
            minX = -1000.0f; maxX = 1000.0f;
            minZ = -1000.0f; maxZ = 1000.0f;
        }
        lua_createtable(s, 0, 8);
        lua_pushnumber(s, minX);
        lua_setfield(s, -2, "minX");
        lua_pushnumber(s, maxX);
        lua_setfield(s, -2, "maxX");
        lua_pushnumber(s, minZ);
        lua_setfield(s, -2, "minZ");
        lua_pushnumber(s, maxZ);
        lua_setfield(s, -2, "maxZ");
        lua_pushnumber(s, maxX - minX);
        lua_setfield(s, -2, "width");
        lua_pushnumber(s, maxZ - minZ);
        lua_setfield(s, -2, "height");
        lua_pushnumber(s, (minX + maxX) * 0.5f);
        lua_setfield(s, -2, "centerX");
        lua_pushnumber(s, (minZ + maxZ) * 0.5f);
        lua_setfield(s, -2, "centerZ");
        lua_setfield(s, -2, "bounds");

        return 1;
    });

    lua_call(L, 1, 1);
    return 1;
}

bool shouldDrawMinimap() {
    const bool visible = J2DManager::instance().isMinimapVisible();
    static bool sLastReported = true;
    if (visible != sLastReported) {
        LOG_INFO("cr::mod::api::shouldDrawMinimap changed to: {}", visible);
        sLastReported = visible;
    }
    return visible;
}

} // namespace cr::mod::api

namespace cr::mod::bmg {

void onSetMessageIndex(void* msgObj, u32 msgId, u32 revoArg, int setCtrl) {
    cr::mod::api::J2DManager::instance().onSetMessageIndex(msgObj, msgId, revoArg, setCtrl);
}

void onSetMessageID(void* ctrl, u32 msgId) {
    cr::mod::api::J2DManager::instance().onSetMessageID(ctrl, msgId);
}

void onSetMessageCode(void* ctrl, u16 groupId, u16 messageIndex) {
    cr::mod::api::J2DManager::instance().onSetMessageCode(ctrl, groupId, messageIndex);
}

void onGetString(u32 stringId, char* out, size_t outCap) {
    cr::mod::api::J2DManager::instance().onGetString(stringId, out, outCap);
}

void onFlowMessage(u32 flowId, u16 infIndex, u32 msgId) {
    cr::mod::api::J2DManager::instance().onFlowMessage(flowId, infIndex, msgId);
}

void onShopSlotsReady(const u8* itemNos, const u16* msgIndices, u8 count) {
    cr::mod::api::J2DManager::instance().onShopSlotsReady(itemNos, msgIndices, count);
}

void setActiveShopItem(u8 vanillaItem) {
    cr::mod::api::J2DManager::instance().setActiveShopItem(vanillaItem);
}

void clearActiveShopItem() {
    cr::mod::api::J2DManager::instance().clearActiveShopItem();
}

u8 getActiveShopItem() {
    return cr::mod::api::J2DManager::instance().getActiveShopItem();
}

bool shouldSkipBottleCheck(u8 itemNo) {
    return cr::mod::api::J2DManager::instance().shouldSkipBottleCheck(itemNo);
}

u32 fontColor(u8 colorNo) {
    static const u32 colorTable[12] = {
        0xFFFFFFFF, 0xF07878FF, 0xAADC8CFF, 0xA0B4DCFF, 0xDCDC82FF,
        0xB4C8E6FF, 0xC8A0DCFF, 0xFFFFFFFF, 0xDCAA78FF,
        0x4BBE4BFF, 0x4B96D7FF, 0xBFBFBFFF,
    };
    return colorNo <= 11 ? colorTable[colorNo] : 0xFFFFFFFF;
}

} // namespace cr::mod::bmg



