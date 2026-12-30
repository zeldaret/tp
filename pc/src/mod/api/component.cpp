#include "cr/mod/api/component.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/running_mod.hpp"
#include "f_op/f_op_actor_mng.h"

#include <lua.h>
#include <lualib.h>
#include <petrichor/petrichor.h>
#include <sol/sol.hpp>

#include <algorithm>

namespace cr::mod::api {

ComponentManager &ComponentManager::instance() {
    static ComponentManager s_instance;
    return s_instance;
}

bool ComponentManager::add(fopAc_ac_c* actor, std::string_view name, std::string_view modId, int luaRef) {
    if (!actor || name.empty() || luaRef == LUA_NOREF) return false;

    bool hasExecute = false;
    bool hasDraw = false;
    lua_State* L = petrichor::lua_state();
    if (L) {
        lua_rawgeti(L, LUA_REGISTRYINDEX, luaRef);
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "onExecute");
            hasExecute = lua_isfunction(L, -1) != 0;
            lua_pop(L, 1);

            lua_getfield(L, -1, "onDraw");
            hasDraw = lua_isfunction(L, -1) != 0;
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }

    const fpc_ProcID id = fopAcM_GetID(actor);
    auto& vec = m_components[id];
    for (auto& comp : vec) {
        if (comp.name == name) {
            comp.modId = modId;
            comp.luaRef = luaRef;
            comp.hasExecute = hasExecute;
            comp.hasDraw = hasDraw;
            return true;
        }
    }
    vec.push_back(ActorComponent{std::string(name), std::string(modId), luaRef, hasExecute, hasDraw});
    return true;
}

bool ComponentManager::remove(fopAc_ac_c* actor, std::string_view name) {
    if (!actor || name.empty()) return false;
    const fpc_ProcID id = fopAcM_GetID(actor);
    auto it = m_components.find(id);
    if (it == m_components.end()) return false;
    auto& vec = it->second;
    const size_t before = vec.size();
    std::erase_if(vec, [name](const ActorComponent& c) { return c.name == name; });
    if (vec.empty()) {
        m_components.erase(it);
    }
    return vec.size() != before;
}

int ComponentManager::get(fopAc_ac_c* actor, std::string_view name) const {
    if (!actor || name.empty()) return LUA_NOREF;
    const fpc_ProcID id = fopAcM_GetID(actor);
    auto it = m_components.find(id);
    if (it == m_components.end()) return LUA_NOREF;
    for (const auto& comp : it->second) {
        if (comp.name == name) return comp.luaRef;
    }
    return LUA_NOREF;
}

bool ComponentManager::has(fopAc_ac_c* actor, std::string_view name) const {
    return get(actor, name) != LUA_NOREF;
}

void ComponentManager::onActorExecute(fopAc_ac_c* actor) {
    if (!actor || m_components.empty()) return;
    auto it = m_components.find(fopAcM_GetID(actor));
    if (it == m_components.end()) return;

    for (const auto& comp : it->second) {
        if (!comp.hasExecute || comp.luaRef == LUA_NOREF) continue;
        lua_State* L = petrichor::lua_state();
        if (!L) continue;
        lua_rawgeti(L, LUA_REGISTRYINDEX, comp.luaRef);
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "onExecute");
            lua_pushvalue(L, -2);
            lua_pushlightuserdata(L, actor);
            running::RunScope running(comp.modId);
            lua_pcall(L, 2, 0, 0);
        }
        lua_pop(L, 1);
    }
}

void ComponentManager::onActorDraw(fopAc_ac_c* actor) {
    if (!actor || m_components.empty()) return;
    auto it = m_components.find(fopAcM_GetID(actor));
    if (it == m_components.end()) return;

    for (const auto& comp : it->second) {
        if (!comp.hasDraw || comp.luaRef == LUA_NOREF) continue;
        lua_State* L = petrichor::lua_state();
        if (!L) continue;
        lua_rawgeti(L, LUA_REGISTRYINDEX, comp.luaRef);
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "onDraw");
            lua_pushvalue(L, -2);
            lua_pushlightuserdata(L, actor);
            running::RunScope running(comp.modId);
            lua_pcall(L, 2, 0, 0);
        }
        lua_pop(L, 1);
    }
}

void ComponentManager::onUpdate() {
    if (m_components.empty()) return;
    for (auto it = m_components.begin(); it != m_components.end();) {
        if (fopAcM_SearchByID(it->first) == nullptr) {
            it = m_components.erase(it);
        } else {
            ++it;
        }
    }
}

void ComponentManager::onModUnload(std::string_view modId) {
    if (modId.empty() || m_components.empty()) return;
    for (auto it = m_components.begin(); it != m_components.end();) {
        auto& vec = it->second;
        std::erase_if(vec, [modId](const ActorComponent& c) { return c.modId == modId; });
        if (vec.empty()) {
            it = m_components.erase(it);
        } else {
            ++it;
        }
    }
}

void ComponentManager::onShutdown() {
    m_components.clear();
}

int openCourageComponents(lua_State *L) {
    sol::state_view lua(L);
    sol::table components = lua.create_table();

    components["add"] = [](sol::this_state s, void* actorPtr, const char* name, sol::table instance) -> bool {
        if (!actorPtr || !name || !fopAc_IsActor(actorPtr)) return false;
        lua_State* state = s.lua_state();
        instance.push();
        int ref = lua_ref(state, -1);
        lua_pop(state, 1);
        return ComponentManager::instance().add(static_cast<fopAc_ac_c*>(actorPtr), name, activeModId(), ref);
    };

    components["remove"] = [](void* actorPtr, const char* name) -> bool {
        if (!actorPtr || !name || !fopAc_IsActor(actorPtr)) return false;
        return ComponentManager::instance().remove(static_cast<fopAc_ac_c*>(actorPtr), name);
    };

    components["get"] = [](sol::this_state s, void* actorPtr, const char* name) -> sol::object {
        if (!actorPtr || !name || !fopAc_IsActor(actorPtr)) return sol::make_object(s, sol::lua_nil);
        int ref = ComponentManager::instance().get(static_cast<fopAc_ac_c*>(actorPtr), name);
        if (ref == LUA_NOREF) return sol::make_object(s, sol::lua_nil);
        lua_State* state = s.lua_state();
        lua_rawgeti(state, LUA_REGISTRYINDEX, ref);
        sol::table obj = sol::stack::get<sol::table>(state, -1);
        lua_pop(state, 1);
        return obj;
    };

    components["has"] = [](void* actorPtr, const char* name) -> bool {
        if (!actorPtr || !name || !fopAc_IsActor(actorPtr)) return false;
        return ComponentManager::instance().has(static_cast<fopAc_ac_c*>(actorPtr), name);
    };

    components.push();
    return 1;
}

} // namespace cr::mod::api

