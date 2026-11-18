#ifndef CR_MOD_API_ATTENTION_HPP
#define CR_MOD_API_ATTENTION_HPP

#include "cr/mod/module.hpp"

#include "dolphin/types.h"

#include <string_view>

struct lua_State;
class fopAc_ac_c;

namespace cr::mod::api {

struct AttentionParams {
    int type = 0;
    int distance = -1;
    f32 offsetX = 0.0f;
    f32 offsetY = 0.0f;
    f32 offsetZ = 0.0f;
    bool canTalk = true;
    int message = 0;
};

class AttentionManager : public IModModule {
public:
    static AttentionManager &instance();

    void install();
    void update();
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }
    void onUpdate() override { update(); }

    bool enroll(void *actorPtr, const AttentionParams &params);
    bool withdraw(void *actorPtr);
    bool setMessage(void *actorPtr, int message);
    bool setOffset(void *actorPtr, f32 x, f32 y, f32 z);
    bool isTalking(void *actorPtr) const;
    bool requestZHint(void *actorPtr, int priority);

    void releaseMod(std::string_view modId);
    void onActorPostExec(fopAc_ac_c *actor);

private:
    AttentionManager() = default;
};

int openCourageAttention(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_ATTENTION_HPP

