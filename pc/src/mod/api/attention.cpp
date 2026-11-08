#include "cr/mod/api/attention.hpp"

#include "cr/mod/api/component.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"

#include "d/d_com_inf_game.h"
#include "d/d_msg_flow.h"
#include "f_op/f_op_actor.h"
#include "f_op/f_op_actor_mng.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" {
extern void (*g_crAttnActorPostExecHook)(fopAc_ac_c*);
}

namespace cr::mod::api {
namespace {

struct AttentionEntry {
    fopAc_ac_c* actor = nullptr;
    fpc_ProcID actorId = fpcM_ERROR_PROCESS_ID_e;
    std::string modId;
    u32 flags = 0;
    int distance = -1;
    f32 offX = 0.0f;
    f32 offY = 0.0f;
    f32 offZ = 0.0f;
    bool canTalk = true;
    int message = 0;
    bool flowActive = false;
    bool talking = false;
    dMsgFlow_c flow{};

    ~AttentionEntry() {
        if (flowActive) {
            flow.remove();
        }
    }
};

std::vector<std::unique_ptr<AttentionEntry>> s_entries;
std::unordered_map<fpc_ProcID, AttentionEntry*> s_actorEntries;

void rebuildActorMap() {
    s_actorEntries.clear();
    for (const auto& e : s_entries) {
        s_actorEntries[e->actorId] = e.get();
    }
}

AttentionEntry* findByActor(void* actorPtr) {
    if (!actorPtr) return nullptr;
    const fpc_ProcID id = fopAcM_GetID(static_cast<fopAc_ac_c*>(actorPtr));
    auto it = s_actorEntries.find(id);
    if (it != s_actorEntries.end() && it->second->actor == static_cast<fopAc_ac_c*>(actorPtr)) {
        return it->second;
    }
    return nullptr;
}

u32 flagsForType(int type) {
    switch (type) {
    case -1:                  return 0;
    case fopAc_attn_LOCK_e:   return fopAc_AttnFlag_LOCK_e;
    case fopAc_attn_BATTLE_e: return fopAc_AttnFlag_BATTLE_e;
    case fopAc_attn_SPEAK_e:  return fopAc_AttnFlag_SPEAK_e;
    case fopAc_attn_CHECK_e:  return fopAc_AttnFlag_CHECK_e;
    default:                  return fopAc_AttnFlag_TALK_e;
    }
}

int attnTypeFromName(const char* name) {
    if (!name) return fopAc_attn_TALK_e;
    if (!std::strcmp(name, "none")) return -1;
    if (!std::strcmp(name, "lock")) return fopAc_attn_LOCK_e;
    if (!std::strcmp(name, "battle")) return fopAc_attn_BATTLE_e;
    if (!std::strcmp(name, "speak")) return fopAc_attn_SPEAK_e;
    if (!std::strcmp(name, "check")) return fopAc_attn_CHECK_e;
    return fopAc_attn_TALK_e;
}

void refresh(AttentionEntry* e) {
    fopAc_ac_c* actor = e->actor;
    actor->attention_info.position.x = actor->current.pos.x + e->offX;
    actor->attention_info.position.y = actor->current.pos.y + e->offY;
    actor->attention_info.position.z = actor->current.pos.z + e->offZ;
    if (e->flags != 0) {
        actor->attention_info.flags |= e->flags;
        if (e->distance >= 0) {
            actor->attention_info.distances[fopAc_attn_TALK_e] = static_cast<u8>(e->distance);
            actor->attention_info.distances[fopAc_attn_SPEAK_e] = static_cast<u8>(e->distance);
        }
    } else {
        actor->attention_info.flags = 0;
    }

    if (e->canTalk && !dComIfGp_event_runCheck()) {
        actor->eventInfo.onCondition(dEvtCnd_CANTALK_e);
    }

    if (actor->eventInfo.checkCommandTalk()) {
        e->talking = true;
        if (!e->flowActive) {
            if (e->message <= 0) {
                dComIfGp_event_reset();
                e->talking = false;
                return;
            }
            e->flow.init(actor, e->message, 0, nullptr);
            e->flowActive = true;
        } else if (e->flow.doFlow(actor, nullptr, 0)) {
            dComIfGp_event_reset();
            e->flowActive = false;
            e->talking = false;
        }
    } else if (e->flowActive) {
        e->flowActive = false;
        e->talking = false;
    } else {
        e->talking = false;
    }
}

void onActorPostExecCallback(fopAc_ac_c* actor) {
    AttentionManager::instance().onActorPostExec(actor);
    ComponentManager::instance().onActorExecute(actor);
}

} // namespace

AttentionManager &AttentionManager::instance() {
    static AttentionManager s_instance;
    return s_instance;
}

void AttentionManager::install() {
    g_crAttnActorPostExecHook = onActorPostExecCallback;
}

void AttentionManager::update() {
    bool removed = false;
    for (size_t i = 0; i < s_entries.size();) {
        AttentionEntry* e = s_entries[i].get();
        if (fopAcM_SearchByID(e->actorId) != e->actor) {
            e->flowActive = false;
            s_entries.erase(s_entries.begin() + i);
            removed = true;
            continue;
        }
        ++i;
    }
    if (removed) {
        rebuildActorMap();
    }
}

void AttentionManager::shutdown() {
    for (auto& e : s_entries) {
        e->flowActive = false;
    }
    s_entries.clear();
    s_actorEntries.clear();
}

bool AttentionManager::enroll(void *actorPtr, const AttentionParams &params) {
    if (!actorPtr || !fopAc_IsActor(actorPtr)) return false;
    auto* actor = static_cast<fopAc_ac_c*>(actorPtr);
    AttentionEntry* e = findByActor(actorPtr);
    if (!e) {
        auto entry = std::make_unique<AttentionEntry>();
        entry->actor = actor;
        entry->actorId = fopAcM_GetID(actor);
        entry->modId = std::string(activeModId());
        e = entry.get();
        s_actorEntries[entry->actorId] = e;
        s_entries.push_back(std::move(entry));
    }
    e->flags = flagsForType(params.type);
    e->distance = params.distance;
    e->offX = params.offsetX;
    e->offY = params.offsetY;
    e->offZ = params.offsetZ;
    e->canTalk = params.canTalk;
    e->message = params.message;
    return true;
}

bool AttentionManager::withdraw(void *actorPtr) {
    if (!actorPtr) return false;
    const fpc_ProcID id = fopAcM_GetID(static_cast<fopAc_ac_c*>(actorPtr));
    auto it = s_actorEntries.find(id);
    if (it == s_actorEntries.end() || it->second->actor != static_cast<fopAc_ac_c*>(actorPtr)) {
        return false;
    }
    s_actorEntries.erase(it);
    std::erase_if(s_entries, [id](const std::unique_ptr<AttentionEntry>& entry) {
        return entry->actorId == id;
    });
    return true;
}

bool AttentionManager::setMessage(void *actorPtr, int message) {
    AttentionEntry* e = findByActor(actorPtr);
    if (!e) return false;
    e->message = message;
    return true;
}

bool AttentionManager::setOffset(void *actorPtr, f32 x, f32 y, f32 z) {
    AttentionEntry* e = findByActor(actorPtr);
    if (!e) return false;
    e->offX = x;
    e->offY = y;
    e->offZ = z;
    return true;
}

bool AttentionManager::isTalking(void *actorPtr) const {
    AttentionEntry* e = findByActor(actorPtr);
    return e != nullptr && e->talking;
}

bool AttentionManager::requestZHint(void *actorPtr, int priority) {
    if (!actorPtr || !fopAc_IsActor(actorPtr)) return false;
    return dComIfGp_att_ZHintRequest(static_cast<fopAc_ac_c*>(actorPtr), priority) != 0;
}

void AttentionManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    const size_t before = s_entries.size();
    std::erase_if(s_entries, [modId](const std::unique_ptr<AttentionEntry>& e) {
        return e->modId == modId;
    });
    if (s_entries.size() != before) {
        rebuildActorMap();
    }
}

void AttentionManager::onActorPostExec(fopAc_ac_c *actor) {
    if (!actor || s_actorEntries.empty()) return;
    auto it = s_actorEntries.find(fopAcM_GetID(actor));
    if (it == s_actorEntries.end() || it->second->actor != actor) return;
    refresh(it->second);
}

int openCourageAttention(lua_State *L) {
    sol::state_view lua(L);
    sol::table attn = lua.create_table();

    attn["enroll"] = [](void* actor, sol::optional<sol::table> opt) -> bool {
        if (!actor) return false;
        AttentionParams p{};
        p.type = fopAc_attn_TALK_e;
        p.distance = -1;
        p.canTalk = true;
        if (opt) {
            sol::optional<std::string> type = (*opt)["type"];
            if (type) p.type = attnTypeFromName(type->c_str());
            p.distance = opt->get_or("distance", -1);
            p.canTalk = opt->get_or("can_talk", true);
            p.message = opt->get_or("message", 0);
            sol::optional<sol::table> off = (*opt)["offset"];
            if (off) {
                p.offsetX = (*off)[1].get_or(0.0f);
                p.offsetY = (*off)[2].get_or(0.0f);
                p.offsetZ = (*off)[3].get_or(0.0f);
            }
        }
        return AttentionManager::instance().enroll(actor, p);
    };

    attn["withdraw"] = [](void* actor) -> bool {
        return actor ? AttentionManager::instance().withdraw(actor) : false;
    };

    attn["set_message"] = [](void* actor, int message) -> bool {
        return actor ? AttentionManager::instance().setMessage(actor, message) : false;
    };

    attn["set_offset"] = [](void* actor, float x, float y, float z) -> bool {
        return actor ? AttentionManager::instance().setOffset(actor, x, y, z) : false;
    };

    attn["is_talking"] = [](void* actor) -> bool {
        return actor ? AttentionManager::instance().isTalking(actor) : false;
    };

    attn["z_hint"] = [](void* actor, sol::optional<int> prio) -> bool {
        return actor ? AttentionManager::instance().requestZHint(actor, prio.value_or(0)) : false;
    };

    sol::stack::push(L, attn);
    return 1;
}

} // namespace cr::mod::api

