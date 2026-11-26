#ifndef CR_MOD_API_COMPONENT_HPP
#define CR_MOD_API_COMPONENT_HPP

#include "cr/mod/module.hpp"
#include "f_pc/f_pc_manager.h"
#include "f_op/f_op_actor.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct lua_State;

namespace cr::mod::api {

struct ActorComponent {
    std::string name;
    std::string modId;
    int luaRef = -1;
    bool hasExecute = false;
    bool hasDraw = false;
};

class ComponentManager : public IModModule {
public:
    static ComponentManager &instance();

    bool add(fopAc_ac_c* actor, std::string_view name, std::string_view modId, int luaRef);
    bool remove(fopAc_ac_c* actor, std::string_view name);
    int  get(fopAc_ac_c* actor, std::string_view name) const;
    bool has(fopAc_ac_c* actor, std::string_view name) const;

    void onActorExecute(fopAc_ac_c* actor);
    void onActorDraw(fopAc_ac_c* actor);

    void onModUnload(std::string_view modId) override;
    void onShutdown() override;
    void onUpdate() override;

private:
    ComponentManager() = default;
    std::unordered_map<fpc_ProcID, std::vector<ActorComponent>> m_components;
};

int openCourageComponents(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_COMPONENT_HPP

