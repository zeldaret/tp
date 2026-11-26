#ifndef CR_MOD_API_ACTOR_CLASS_HPP
#define CR_MOD_API_ACTOR_CLASS_HPP

#include "cr/mod/module.hpp"
#include "dolphin/types.h"
#include "f_pc/f_pc_manager.h"

#include <string_view>
#include <vector>

struct lua_State;
class fopAc_ac_c;
class cXyz;

namespace cr::mod::api {

struct LuaHitInfo {
    fopAc_ac_c *hitter = nullptr;
    int damage = 0;
    bool isHeavy = false;
};

class ActorClassManager : public IModModule {
public:
    static ActorClassManager &instance();

    void onModUnload(std::string_view modId) override;
    void onShutdown() override;
    void onUpdate() override;

    fopAc_ac_c *findActor(fpc_ProcID id) const;
    fpc_ProcID getId(fopAc_ac_c *actor) const;
    bool deleteActor(fpc_ProcID id);
    bool isLuaActor(fopAc_ac_c *actor) const;
    bool isCarried(fopAc_ac_c *actor) const;
    bool getHitInfo(fopAc_ac_c *actor, LuaHitInfo &outHit) const;

    void setNpcLookTargets(std::vector<cXyz> targets);
    void setEnemyTargets(int mode, std::vector<cXyz> targets);

    void enableAnimCapture(bool enable);
    bool isAnimCaptureEnabled() const { return m_animCaptureEnabled; }

    void enableHitCapture(bool enable);
    bool isHitCaptureEnabled() const { return m_hitCaptureEnabled; }

    void clearSyncState();

private:
    ActorClassManager() = default;

    bool m_animCaptureEnabled = false;
    bool m_hitCaptureEnabled = false;
};

int openCourageApiActorClass(lua_State *L);
int openCourageApiModel(lua_State *L);

} // namespace cr::mod::api

namespace cr::mod {
using api::openCourageApiActorClass;
using api::openCourageApiModel;
}

#endif // CR_MOD_API_ACTOR_CLASS_HPP
