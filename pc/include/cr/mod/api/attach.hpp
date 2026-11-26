#ifndef CR_MOD_API_ATTACH_HPP
#define CR_MOD_API_ATTACH_HPP

#include "cr/mod/module.hpp"

#include "dolphin/types.h"

#include <cstdint>
#include <string_view>
#include <vector>

struct lua_State;
class fopAc_ac_c;

namespace cr::mod::api {

struct JointPair {
    int dst;
    int src;
};

class AttachmentManager : public IModModule {
public:
    static AttachmentManager &instance();

    void install();
    void update();
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }
    void onUpdate() override { update(); }

    int attach(void *actorPtr, const char *arcName, int resIdx, int baseJoint,
               const JointPair *pairs, int numPairs);
    bool isReady(int id) const;
    bool setOffset(int id, f32 tx, f32 ty, f32 tz, s16 rx, s16 ry, s16 rz);
    bool setShapeVis(int id, int matIdx, bool visible);
    void detach(int id);
    void detachAll(void *actorPtr);
    void releaseMod(std::string_view modId);

    void onActorDraw(fopAc_ac_c *actor);

private:
    AttachmentManager() = default;
};

int openCourageAttach(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_ATTACH_HPP

