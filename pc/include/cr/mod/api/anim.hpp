#ifndef CR_MOD_API_ANIM_HPP
#define CR_MOD_API_ANIM_HPP

#include "cr/mod/module.hpp"

#include "dolphin/types.h"

#include <cstdint>
#include <string_view>
#include <vector>

struct lua_State;
class fopAc_ac_c;

namespace cr::mod::api {

struct AnimParams {
    bool loop = true;
    f32 rate = 1.0f;
    f32 startFrame = 0.0f;
    const int *joints = nullptr;
    int numJoints = 0;
};

struct JointTransform {
    int joint = -1;
    bool hasScale = false;
    f32 scaleX = 1.0f;
    f32 scaleY = 1.0f;
    f32 scaleZ = 1.0f;
    bool hasRot = false;
    s16 rotX = 0;
    s16 rotY = 0;
    s16 rotZ = 0;
};

class AnimationManager : public IModModule {
public:
    static AnimationManager &instance();

    void install();
    void update();
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }
    void onUpdate() override { update(); }

    int play(void *actorPtr, const char *arcName, int resIdx, const AnimParams *params);
    bool isReady(int id) const;
    bool isDone(int id) const;
    f32 getFrame(int id) const;
    bool setFrame(int id, f32 frame);
    bool setRate(int id, f32 rate);
    void stop(int id);
    void stopAll(void *actorPtr);

    bool setJointTransform(void *actorPtr, const JointTransform &xf);
    void clearJointTransforms(void *actorPtr);

    void releaseMod(std::string_view modId);

    void onActorPreDraw(fopAc_ac_c *actor);

private:
    AnimationManager() = default;
};

int openCourageAnim(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_ANIM_HPP

