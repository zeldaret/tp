#ifndef CR_MOD_HOOKS_HPP
#define CR_MOD_HOOKS_HPP

#include <augment/augment.hpp>

#include <optional>
#include <string>
#include <string_view>

class fopAc_ac_c;
class mDoExt_morf_c;
class mDoExt_baseAnm;
class mDoExt_bckAnm;
class J3DModel;
class daNpcT_MotionSeqMngr_c;
class cXyz;
class csXyz;

namespace cr::mod::hooks {
    enum class Phase {
        Before,
        After,
        Replace,
    };

    struct LuaHook {
        std::string symbol;
        Phase phase = Phase::Before;
        int fnRef = -1;
        int priority = 0;
        std::string tag;
    };

    std::optional<Phase> parsePhase(std::string_view name);

    int add(std::string_view modId, LuaHook hook, std::string &error);

    bool remove(int id, std::string_view requester);

    void releaseMod(std::string_view modId);

    void releaseAll(bool stateAlive);

    void reprioritize();

    void flush();

    AugmentCtx *currentCtx();

    std::string_view currentSymbol();

    void **currentArgs();
    int currentArgCount();

    void setAvailable(bool available);

    bool blocked(std::string_view symbol);

    std::optional<std::string> symbolOf(std::string_view name);

    template <typename... Args>
    using Hook = void (*)(Args...);

    template <typename R, typename... Args>
    using HookR = R (*)(Args...);

    inline Hook<mDoExt_morf_c*>                morf          = nullptr;
    inline Hook<mDoExt_baseAnm*>               baseAnm       = nullptr;
    inline Hook<fopAc_ac_c*>                   actorPreExec  = nullptr;
    inline Hook<fopAc_ac_c*>                   actorPostExec = nullptr;
    inline Hook<fopAc_ac_c*>                   actorPreDraw  = nullptr;
    inline Hook<fopAc_ac_c*>                   actorPostDraw = nullptr;
    inline Hook<J3DModel*>                     modelEntry    = nullptr;
    inline Hook<daNpcT_MotionSeqMngr_c*>       npcMotion     = nullptr;
    inline Hook<J3DModel*>                     modelCalc     = nullptr;
    inline Hook<mDoExt_bckAnm*, f32*>          bckEntry      = nullptr;
    inline Hook<fopAc_ac_c*>                   attachActorDraw   = nullptr;
    inline Hook<fopAc_ac_c*>                   animActorPreDraw  = nullptr;
    inline Hook<fopAc_ac_c*>                                    attnActorPostExec = nullptr;
    inline Hook<fopAc_ac_c*, fopAc_ac_c*, u32, u8, const cXyz*>       hit         = nullptr;
    inline Hook<u16, const cXyz*, const csXyz*, const cXyz*, u8>      particle    = nullptr;
    inline Hook<u32, u16, const cXyz*, const csXyz*, const cXyz*, u8> particleKey = nullptr;

    inline HookR<void*, const char*, int> resRedirect = nullptr;

    inline fopAc_ac_c*                         cameraFollow  = nullptr;
}

#endif
