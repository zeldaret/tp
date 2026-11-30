#include "cr/mod/api/actor_class.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/game_api.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/module.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/mod/hooks.hpp"

#include "SSystem/SComponent/c_sxyz.h"
#include "SSystem/SComponent/c_xyz.h"
#include "d/actor/d_a_alink.h"
#include "d/actor/d_a_npc.h"
#include "d/d_bg_s_acch.h"
#include "d/d_camera.h"
#include "d/d_bg_s_gnd_chk.h"
#include "d/d_cc_d.h"
#include "d/d_resorce.h"
#include "res/Object/Always.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "SSystem/SComponent/c_counter.h"
#include "d/d_kankyo.h"
#include "f_op/f_op_actor_iter.h"
#include "f_op/f_op_actor_mng.h"
#include "f_pc/f_pc_draw_priority.h"
#include "f_pc/f_pc_layer.h"
#include "f_pc/f_pc_leaf.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"
#include "f_pc/f_pc_profile.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "JSystem/J3DGraphAnimator/J3DModelData.h"

#include <lua.h>
#include <lualib.h>
#include <petrichor/petrichor.h>

#include <algorithm>
#include <memory>
#include <string>
#include <chrono>
#include <unordered_map>
#include <vector>

namespace {

int gTargetMode = 0;
std::vector<cXyz> gTargetProxies;
std::vector<cXyz> gLookProxies;

struct ActorClassDef {
    std::string modId;
    int refHeap = LUA_NOREF;
    int refCreate = LUA_NOREF;
    int refExecute = LUA_NOREF;
    int refDraw = LUA_NOREF;
    int refDelete = LUA_NOREF;
    u32 heapSize = 0x40000;
    bool hasCull = false;
    f32 cull[6] = {};
    bool hasCollider = false;
    f32 colRadius = 40.0f;
    f32 colHeight = 120.0f;
    f32 colOffsetY = 0.0f;
    bool hasMove = false;
    f32 moveRadius = 40.0f;
    f32 moveHeight = 100.0f;
    bool hasCarry = false;
    f32 carryDist = 42.0f;
    f32 carryOffY = 100.0f;
    bool hasTarget = false;
    f32 targetDist = 62.0f;
    f32 targetOffY = 90.0f;
    bool alive = false;
    std::vector<fpc_ProcID> spawned;
};

std::vector<ActorClassDef> &classes() {
    static std::vector<ActorClassDef> s;
    return s;
}

ActorClassDef *classOf(u32 id) {
    auto &c = classes();
    if (id >= c.size() || !c[id].alive)
        return nullptr;
    return &c[id];
}

void releaseRef(lua_State *L, int &ref) {
    if (ref != LUA_NOREF && L)
        lua_unref(L, ref);
    ref = LUA_NOREF;
}

constexpr u32 kClassMask = 0xFFF;
constexpr int kInitShift = 12;

std::vector<int> &initRefs() {
    static std::vector<int> s(1, LUA_NOREF);
    return s;
}

static dCcD_SrcSph l_luaAtSphSrc = {
    {
        {0x0, {{0x0, 0x0, 0x0}, {0x0, 0x0}, 0x0}},
        {dCcD_SE_NONE, 0x0, 0x0, 0x0, 0x1},
        {dCcD_SE_NONE, 0x0, 0x0, 0x0, 0x0},
        {0x0},
    },
    {
        {{0.0f, 0.0f, 0.0f}, 70.0f}
    }
};

struct PendingInject {
    cXyz pos;
    u32 atType;
    u8 atp;
};

std::vector<PendingInject> &pendingInjects() {
    static std::vector<PendingInject> v;
    return v;
}

static dCcD_SrcCyl l_luaCylSrc = {
    {
        {0x0, {{0x0, 0x0, 0x0}, {0xd8fbfdff, 0x1F}, 0x79}},
        {dCcD_SE_NONE, 0x0, 0x0, 0x0, 0x0},
        {dCcD_SE_NONE, 0x0, 0x0, 0x0, 0x4},
        {0x0},
    },
    {
        {
            {0.0f, 0.0f, 0.0f},
            40.0f,
            120.0f
        }
    }
};

bool callRef(const ActorClassDef &def, int ref, fopAc_ac_c *actor, int stateRef, bool wantBool, const char *what) {
    if (ref == LUA_NOREF)
        return true;
    lua_State *T = cr::mod::lua::callbackThread();
    if (!T)
        return !wantBool;
    const int top = lua_gettop(T);
    lua_rawgeti(T, LUA_REGISTRYINDEX, ref);
    lua_pushlightuserdata(T, actor);
    if (stateRef != LUA_NOREF)
        lua_rawgeti(T, LUA_REGISTRYINDEX, stateRef);
    else
        lua_pushnil(T);
    bool ok = cr::mod::lua::protectedCall(T, 2, wantBool ? 1 : 0, def.modId, what);
    bool result = true;
    if (ok && wantBool) {
        result = lua_isnil(T, -1) ? true : lua_toboolean(T, -1) != 0;
    }
    if (!ok)
        result = !wantBool;
    lua_settop(T, top);
    return result;
}

class daLuaActor_c : public fopAc_ac_c {
public:
    int createHeap() {
        ActorClassDef *def = classOf(parameters & kClassMask);
        if (!def)
            return 0;
        return callRef(*def, def->refHeap, this, mStateRef, true, "ActorClass on_heap") ? 1 : 0;
    }

    int create();

    ~daLuaActor_c() {
        if (cr::mod::hooks::cameraFollow == this)
            cr::mod::hooks::cameraFollow = nullptr;
        if (ActorClassDef *def = classOf(parameters & kClassMask))
            callRef(*def, def->refDelete, this, mStateRef, false, "ActorClass on_delete");
        if (mStateRef != LUA_NOREF) {
            if (lua_State *L = petrichor::lua_state())
                lua_unref(L, mStateRef);
            mStateRef = LUA_NOREF;
        }
    }

    int execute() {
        if (ActorClassDef *def = classOf(parameters & kClassMask)) {
            callRef(*def, def->refExecute, this, mStateRef, false, "ActorClass on_execute");
            if (cr::mod::hooks::cameraFollow == this) {
                attention_info.position.set(current.pos.x, current.pos.y + 110.0f, current.pos.z);
                eyePos = attention_info.position;
            }
            if (def->hasCarry || def->hasTarget) {
                attention_info.position.x = current.pos.x;
                const f32 offY = def->hasTarget ? def->targetOffY : def->carryOffY;
                attention_info.position.y = current.pos.y + offY;
                attention_info.position.z = current.pos.z;
                eyePos = attention_info.position;
            }
            auto &queue = pendingInjects();
            if (!queue.empty() && mHasCyl) {
                if (!mAtSphReady) {
                    mAtSph.Set(l_luaAtSphSrc);
                    mAtSph.SetStts(&mStts);
                    mAtSphReady = true;
                }
                PendingInject inj = queue.back();
                queue.pop_back();
                mAtSph.ClrAtHit();
                mAtSph.SetAtType(inj.atType);
                mAtSph.SetAtAtp(inj.atp);
                mAtSph.OnAtSPrmBit(0x1B);
                mAtSph.SetC(inj.pos);
                dComIfG_Ccsp()->Set(&mAtSph);
            }
            if (mHasCyl) {
                cXyz center(current.pos.x, current.pos.y + def->colOffsetY, current.pos.z);
                mCyl.SetC(center);
                mCyl.SetR(def->colRadius);
                mCyl.SetH(def->colHeight);
                dComIfG_Ccsp()->Set(&mCyl);
            }
        }
        return 1;
    }

    int draw() {
        if (ActorClassDef *def = classOf(parameters & kClassMask))
            callRef(*def, def->refDraw, this, mStateRef, false, "ActorClass on_draw");
        return 1;
    }

    int mStateRef = LUA_NOREF;
    bool mHasCyl = false;
    u32 mShadowKey = 0;
    dCcD_Stts mStts;
    dCcD_Cyl mCyl;
    dCcD_Sph mAtSph;
    bool mAtSphReady = false;
    bool mHasAcch = false;
    dBgS_Acch mAcch;
    dBgS_AcchCir mAcchCir;
};

int daLuaActor_createHeap(fopAc_ac_c *i_this) {
    return static_cast<daLuaActor_c *>(i_this)->createHeap();
}

int daLuaActor_c::create() {
    fopAcM_ct(this, daLuaActor_c);

    ActorClassDef *def = classOf(parameters & kClassMask);
    if (!def)
        return cPhs_ERROR_e;

    if (mStateRef == LUA_NOREF) {
        lua_State *L = petrichor::lua_state();
        if (!L)
            return cPhs_ERROR_e;
        const u32 slot = parameters >> kInitShift;
        auto &refs = initRefs();
        if (slot > 0 && slot < refs.size() && refs[slot] != LUA_NOREF) {
            mStateRef = refs[slot];
            refs[slot] = LUA_NOREF;
        } else {
            lua_newtable(L);
            mStateRef = lua_ref(L, -1);
            lua_pop(L, 1);
        }
    }

    if (!fopAcM_entrySolidHeap(this, daLuaActor_createHeap, def->heapSize))
        return cPhs_ERROR_e;

    if (def->hasCull)
        fopAcM_setCullSizeBox(this, def->cull[0], def->cull[1], def->cull[2], def->cull[3], def->cull[4], def->cull[5]);

    if (def->hasCollider) {
        mStts.Init(50, 0, this);
        mStts.SetRoomId(fopAcM_GetRoomNo(this));
        mCyl.Set(l_luaCylSrc);
        mCyl.SetStts(&mStts);
        mHasCyl = true;
    }

    if (def->hasMove) {
        mAcchCir.SetWall(def->moveHeight, def->moveRadius);
        mAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir,
                  fopAcM_GetSpeed_p(this), fopAcM_GetAngle_p(this), fopAcM_GetShapeAngle_p(this));
        gravity = -4.0f;
        maxFallSpeed = -100.0f;
        mHasAcch = true;
    }

    if (def->hasCarry) {
        cLib_onBit<u32>(attention_info.flags, fopAc_AttnFlag_CARRY_e);
        attention_info.distances[fopAc_attn_CARRY_e] = static_cast<u8>(std::min(255.0f, def->carryDist));
        fopAcM_OnCarryType(this, fopAcM_CARRY_LIGHT);
    }

    if (def->hasTarget) {
        cLib_onBit<u32>(attention_info.flags, fopAc_AttnFlag_BATTLE_e);
        attention_info.distances[fopAc_attn_BATTLE_e] = static_cast<u8>(std::min(255.0f, def->targetDist));
        health = 1;
    }

    tevStr.room_no = fopAcM_GetRoomNo(this);
    callRef(*def, def->refCreate, this, mStateRef, false, "ActorClass on_create");
    return cPhs_COMPLEATE_e;
}

int daLuaActor_Create(fopAc_ac_c *i_this) {
    return static_cast<daLuaActor_c *>(i_this)->create();
}

int daLuaActor_Delete(daLuaActor_c *i_this) {
    i_this->~daLuaActor_c();
    return 1;
}

int daLuaActor_Execute(daLuaActor_c *i_this) {
    return i_this->execute();
}

int daLuaActor_Draw(daLuaActor_c *i_this) {
    return i_this->draw();
}

actor_method_class l_daLuaActor_Method = {
    (process_method_func)daLuaActor_Create,  (process_method_func)daLuaActor_Delete,
    (process_method_func)daLuaActor_Execute, (process_method_func)nullptr,
    (process_method_func)daLuaActor_Draw,
};

int takeRef(lua_State *L, int table, const char *field) {
    lua_getfield(L, table, field);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return LUA_NOREF;
    }
    if (!lua_isfunction(L, -1))
        luaL_error(L, "ActorClass.define: '%s' must be a function", field);
    const int ref = lua_ref(L, -1);
    lua_pop(L, 1);
    return ref;
}

int classDefine(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    ActorClassDef def;
    def.modId = cr::mod::activeModId();
    def.refHeap = takeRef(L, 1, "on_heap");
    def.refCreate = takeRef(L, 1, "on_create");
    def.refExecute = takeRef(L, 1, "on_execute");
    def.refDraw = takeRef(L, 1, "on_draw");
    def.refDelete = takeRef(L, 1, "on_delete");

    lua_getfield(L, 1, "heap_size");
    if (lua_isnumber(L, -1))
        def.heapSize = static_cast<u32>(lua_tonumber(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, 1, "cull");
    if (lua_istable(L, -1)) {
        for (int i = 0; i < 6; ++i) {
            lua_rawgeti(L, -1, i + 1);
            def.cull[i] = static_cast<f32>(luaL_optnumber(L, -1, 0.0));
            lua_pop(L, 1);
        }
        def.hasCull = true;
    }
    lua_pop(L, 1);

    lua_getfield(L, 1, "carry");
    if (lua_istable(L, -1)) {
        def.hasCarry = true;
        lua_getfield(L, -1, "distance");
        def.carryDist = static_cast<f32>(luaL_optnumber(L, -1, 42.0));
        lua_pop(L, 1);
        lua_getfield(L, -1, "offset_y");
        def.carryOffY = static_cast<f32>(luaL_optnumber(L, -1, 100.0));
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    lua_getfield(L, 1, "target");
    if (lua_istable(L, -1)) {
        def.hasTarget = true;
        lua_getfield(L, -1, "distance");
        def.targetDist = static_cast<f32>(luaL_optnumber(L, -1, 62.0));
        lua_pop(L, 1);
        lua_getfield(L, -1, "offset_y");
        def.targetOffY = static_cast<f32>(luaL_optnumber(L, -1, 90.0));
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    lua_getfield(L, 1, "movement");
    if (lua_istable(L, -1)) {
        def.hasMove = true;
        lua_getfield(L, -1, "radius");
        def.moveRadius = static_cast<f32>(luaL_optnumber(L, -1, 40.0));
        lua_pop(L, 1);
        lua_getfield(L, -1, "height");
        def.moveHeight = static_cast<f32>(luaL_optnumber(L, -1, 100.0));
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    lua_getfield(L, 1, "collider");
    if (lua_istable(L, -1)) {
        def.hasCollider = true;
        lua_getfield(L, -1, "radius");
        def.colRadius = static_cast<f32>(luaL_optnumber(L, -1, 40.0));
        lua_pop(L, 1);
        lua_getfield(L, -1, "height");
        def.colHeight = static_cast<f32>(luaL_optnumber(L, -1, 120.0));
        lua_pop(L, 1);
        lua_getfield(L, -1, "offset_y");
        def.colOffsetY = static_cast<f32>(luaL_optnumber(L, -1, 0.0));
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    def.alive = true;
    classes().push_back(std::move(def));
    lua_pushinteger(L, static_cast<lua_Integer>(classes().size() - 1));
    return 1;
}

int classSpawn(lua_State *L) {
    cr::mod::requireGameReady(L, "ActorClass.spawn");
    const u32 classId = static_cast<u32>(luaL_checkinteger(L, 1));
    ActorClassDef *def = classOf(classId);
    if (!def)
        luaL_error(L, "ActorClass.spawn: unknown class %d", static_cast<int>(classId));

    const cXyz position(static_cast<f32>(luaL_checknumber(L, 2)), static_cast<f32>(luaL_checknumber(L, 3)),
                        static_cast<f32>(luaL_checknumber(L, 4)));
    const int angleY = luaL_optinteger(L, 5, 0);
    int room = luaL_optinteger(L, 6, -1);

    fopAc_ac_c *anchor = dComIfGp_getLinkPlayer();
    if (!anchor || !anchor->layer_tag.layer) {
        lua_pushnil(L);
        lua_pushstring(L, "no player is loaded");
        return 2;
    }
    if (room < 0)
        room = fopAcM_GetRoomNo(anchor);

    u32 params = classId;
    int initSlot = 0;
    if (lua_istable(L, 7)) {
        lua_pushvalue(L, 7);
        const int ref = lua_ref(L, -1);
        lua_pop(L, 1);
        auto &refs = initRefs();
        for (size_t i = 1; i < refs.size() && initSlot == 0; ++i) {
            if (refs[i] == LUA_NOREF) {
                refs[i] = ref;
                initSlot = static_cast<int>(i);
            }
        }
        if (initSlot == 0) {
            refs.push_back(ref);
            initSlot = static_cast<int>(refs.size() - 1);
        }
        params |= static_cast<u32>(initSlot) << kInitShift;
    }

    const csXyz angle(0, static_cast<s16>(angleY), 0);
    layer_class *previous = fpcLy_CurrentLayer();
    fpcLy_SetCurrentLayer(anchor->layer_tag.layer);
    const fpc_ProcID id = fopAcM_create(fpcNm_LUA_ACTOR_e, params, &position, room, &angle, nullptr, -1);
    fpcLy_SetCurrentLayer(previous);

    if (id == fpcM_ERROR_PROCESS_ID_e) {
        if (initSlot > 0) {
            lua_unref(L, initRefs()[initSlot]);
            initRefs()[initSlot] = LUA_NOREF;
        }
        lua_pushnil(L);
        lua_pushstring(L, "the game refused to create the actor");
        return 2;
    }
    def->spawned.push_back(id);
    lua_pushnumber(L, static_cast<double>(id));
    return 1;
}

daLuaActor_c *checkLuaActor(lua_State *L, int index, const char *what) {
    void *p = cr::mod::lua::checkPointer(L, index, what);
    if (!p || !fopAc_IsActor(p) || fopAcM_GetName(static_cast<fopAc_ac_c *>(p)) != fpcNm_LUA_ACTOR_e)
        luaL_error(L, "%s: not a Lua actor", what);
    return static_cast<daLuaActor_c *>(p);
}

int classFind(lua_State *L);
int classFindAny(lua_State *L);
int classIdOf(lua_State *L);
int classDelete(lua_State *L);
int classState(lua_State *L);
int classCarried(lua_State *L);
int classHit(lua_State *L);
int classLinkBlocking(lua_State *L);
int classLinkReact(lua_State *L);
int classShadow(lua_State *L);
int classShadowAdd(lua_State *L);
int classScanActors(lua_State *L);
int classDrainHits(lua_State *L);
int classHookStats(lua_State *L);
int classSetNpcLookTargets(lua_State *L);
int classSetEnemyTargets(lua_State *L);
int classStageFlagsGet(lua_State *L);
int classStageFlagsSet(lua_State *L);
int classRemoveActor(lua_State *L);
int classInjectHit(lua_State *L);
int classCaptureHits(lua_State *L);
int classAnimState(lua_State *L);
int classAnimDrive(lua_State *L);
int classAuxAnimStates(lua_State *L);
int classAuxAnimDrive(lua_State *L);
int classNpcMotionState(lua_State *L);
int classNpcMotionDrive(lua_State *L);
int classTransformDrive(lua_State *L);
int classPoseState(lua_State *L);
int classPoseDrive(lua_State *L);
int classCaptureAnims(lua_State *L);
int classEventPartners(lua_State *L);

int classFind(lua_State *L) {
    const auto id = static_cast<fpc_ProcID>(luaL_checknumber(L, 1));
    fopAc_ac_c *actor = cr::mod::api::ActorClassManager::instance().findActor(id);
    if (actor == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, actor);
    return 1;
}

int classFindAny(lua_State *L) {
    const auto id = static_cast<fpc_ProcID>(luaL_checknumber(L, 1));
    fopAc_ac_c *actor = cr::mod::gameReady() ? fopAcM_SearchByID(id) : nullptr;
    if (actor == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, actor);
    return 1;
}

int classFindName(lua_State *L) {
    const auto id = luaL_checknumber(L, 1);
    fopAc_ac_c *actor = nullptr;

    if (cr::mod::gameReady()) fopAcM_SearchByName(id, &actor); // see f_pc_name.h for list of all name IDs

    if (actor == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, actor);
    return 1;
}

int classIdOf(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.id_of");
    const fpc_ProcID id = cr::mod::api::ActorClassManager::instance().getId(static_cast<fopAc_ac_c *>(p));
    if (id == fpcM_ERROR_PROCESS_ID_e)
        lua_pushnil(L);
    else
        lua_pushnumber(L, static_cast<double>(id));
    return 1;
}

int classDelete(lua_State *L) {
    const auto id = static_cast<fpc_ProcID>(luaL_checknumber(L, 1));
    cr::mod::api::ActorClassManager::instance().deleteActor(id);
    return 0;
}

int classState(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.state");
    if (!p || !fopAc_IsActor(p) || fopAcM_GetName(static_cast<fopAc_ac_c *>(p)) != fpcNm_LUA_ACTOR_e) {
        lua_pushnil(L);
        return 1;
    }
    auto *actor = static_cast<daLuaActor_c *>(p);
    if (actor->mStateRef == LUA_NOREF)
        lua_pushnil(L);
    else
        lua_rawgeti(L, LUA_REGISTRYINDEX, actor->mStateRef);
    return 1;
}

int classCarried(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.carried");
    lua_pushboolean(L, cr::mod::api::ActorClassManager::instance().isCarried(actor));
    return 1;
}

int classHit(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.hit");
    cr::mod::api::LuaHitInfo hit;
    if (!cr::mod::api::ActorClassManager::instance().getHitInfo(actor, hit)) {
        lua_pushnil(L);
        return 1;
    }
    if (hit.hitter)
        lua_pushlightuserdata(L, hit.hitter);
    else
        lua_pushboolean(L, 1);
    lua_pushinteger(L, hit.damage);
    lua_pushboolean(L, hit.isHeavy);
    return 3;
}

int classLinkBlocking(lua_State *L) {
    const f32 sx = static_cast<f32>(luaL_checknumber(L, 1));
    const f32 sz = static_cast<f32>(luaL_checknumber(L, 2));
    daAlink_c *link = dComIfGp_getLinkPlayer() ? daAlink_getAlinkActorClass() : nullptr;
    bool blocking = false;
    if (link) {
        const s16 toSource = cM_atan2s(sx - link->current.pos.x, sz - link->current.pos.z);
        const s16 diff = static_cast<s16>(toSource - link->shape_angle.y);
        blocking = link->checkUpperGuardAnime() && diff > -0x3000 && diff < 0x3000;
    }
    lua_pushboolean(L, blocking);
    return 1;
}

int classLinkReact(lua_State *L) {
    const f32 sx = static_cast<f32>(luaL_checknumber(L, 1));
    const f32 sz = static_cast<f32>(luaL_checknumber(L, 2));
    const bool large = lua_toboolean(L, 3) != 0;
    const int amount = static_cast<int>(luaL_optinteger(L, 4, 0));
    daAlink_c *link = dComIfGp_getLinkPlayer() ? daAlink_getAlinkActorClass() : nullptr;
    if (!link)
        return 0;
    const s16 toSource = cM_atan2s(sx - link->current.pos.x, sz - link->current.pos.z);
    if (amount > 0)
        link->setDamagePoint(amount, FALSE, TRUE, 0);
    if (large) {
        link->field_0x311e = static_cast<s16>(toSource + 0x8000);
        link->procCoLargeDamageInit(-5, TRUE, 0, 0, nullptr, 0);
    } else {
        link->field_0x3102 = toSource;
        link->procDamageInit(nullptr, TRUE);
    }
    return 0;
}

int classShadow(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.shadow");
    J3DModel *model = static_cast<J3DModel *>(cr::mod::lua::checkPointer(L, 2, "ActorClass.shadow"));
    const f32 range = static_cast<f32>(luaL_optnumber(L, 3, 800.0));
    if (!model)
        return 0;

    dBgS_GndChk gnd;
    cXyz probe(actor->current.pos.x, actor->current.pos.y + 100.0f, actor->current.pos.z);
    gnd.SetPos(&probe);
    const f32 groundY = dComIfG_Bgsp().GroundCross(&gnd);
    if (groundY == -G_CM3D_F_INF)
        return 0;

    cXyz center(actor->current.pos.x, actor->current.pos.y, actor->current.pos.z);
    actor->mShadowKey = dComIfGd_setShadow(actor->mShadowKey, 0, model, &center, range, 0.0f, actor->current.pos.y,
                                           groundY, gnd, &actor->tevStr, 0, 1.0f,
                                           dDlst_shadowControl_c::getSimpleTex());
    return 0;
}

int classMove(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.move");
    if (!actor->mHasAcch)
        luaL_error(L, "ActorClass.move: class was defined without a 'movement' table");
    const f32 dx = static_cast<f32>(luaL_checknumber(L, 2));
    const f32 dz = static_cast<f32>(luaL_checknumber(L, 3));
    actor->old.pos = actor->current.pos;
    actor->current.pos.x += dx;
    actor->current.pos.z += dz;
    if (lua_isnumber(L, 4)) {
        const s16 yaw = static_cast<s16>(static_cast<f32>(lua_tonumber(L, 4)) * (32768.0f / 3.14159265f));
        actor->current.angle.y = yaw;
        actor->shape_angle.y = yaw;
    }
    if (actor->mAcch.ChkGroundHit())
        actor->speed.y = 0.0f;
    else
        actor->speed.y = std::max(actor->speed.y + actor->gravity, actor->maxFallSpeed);
    actor->current.pos.y += actor->speed.y;
    actor->mAcch.CrrPos(dComIfG_Bgsp());
    lua_createtable(L, 0, 4);
    lua_pushboolean(L, actor->mAcch.ChkGroundHit() ? 1 : 0);
    lua_setfield(L, -2, "on_ground");
    lua_pushboolean(L, actor->mAcch.ChkWallHit() ? 1 : 0);
    lua_setfield(L, -2, "wall");
    lua_pushnumber(L, actor->mAcch.GetGroundH());
    lua_setfield(L, -2, "ground_y");
    lua_pushnumber(L, actor->speed.y);
    lua_setfield(L, -2, "fall_speed");
    return 1;
}

int classShadowAdd(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.shadow_add");
    J3DModel *model = static_cast<J3DModel *>(cr::mod::lua::checkPointer(L, 2, "ActorClass.shadow_add"));
    if (model && actor->mShadowKey != 0)
        dComIfGd_addRealShadow(actor->mShadowKey, model);
    return 0;
}

struct FxLive {
    u32 key;
    int ttl;
};

struct FxKeyed {
    u32 localKey = 0;
    int ttl = 0;
};

std::vector<FxLive> g_fxLive;
std::unordered_map<unsigned long long, FxKeyed> g_fxKeyed;

void restoreSwap();
void cleanupStaleActors();
void clearAllSyncState();
void setAnimCaptureHooks(bool on);
void setHitCaptureHook(bool on);

} // namespace

namespace cr::mod::api {

ActorClassManager &ActorClassManager::instance() {
    static ActorClassManager s;
    return s;
}

void ActorClassManager::enableAnimCapture(bool enable) {
    m_animCaptureEnabled = enable;
    setAnimCaptureHooks(enable);
}

void ActorClassManager::enableHitCapture(bool enable) {
    m_hitCaptureEnabled = enable;
    setHitCaptureHook(enable);
}

void ActorClassManager::clearSyncState() {
    clearAllSyncState();
}

void ActorClassManager::onModUnload(std::string_view modId) {
    lua_State *L = petrichor::lua_state();
    for (ActorClassDef &def : classes()) {
        if (!def.alive || def.modId != modId)
            continue;
        if (cr::mod::gameReady()) {
            for (fpc_ProcID id : def.spawned) {
                fopAc_ac_c *actor = fopAcM_SearchByID(id);
                if (actor && fopAcM_GetName(actor) == fpcNm_LUA_ACTOR_e)
                    fopAcM_delete(actor);
            }
        }
        def.spawned.clear();
        def.alive = false;
        releaseRef(L, def.refHeap);
        releaseRef(L, def.refCreate);
        releaseRef(L, def.refExecute);
        releaseRef(L, def.refDraw);
        releaseRef(L, def.refDelete);
    }
}

void ActorClassManager::onShutdown() {
    enableAnimCapture(false);
    enableHitCapture(false);
    clearSyncState();
}

void ActorClassManager::onUpdate() {
    restoreSwap();
    cleanupStaleActors();

    if (!cr::mod::gameReady())
        return;
    for (auto it = g_fxKeyed.begin(); it != g_fxKeyed.end();) {
        if (--it->second.ttl > 0) {
            ++it;
            continue;
        }
        if (JPABaseEmitter *emitter = dComIfGp_particle_getEmitter(it->second.localKey))
            emitter->becomeInvalidEmitter();
        it = g_fxKeyed.erase(it);
    }
    if (g_fxLive.empty())
        return;
    for (auto it = g_fxLive.begin(); it != g_fxLive.end();) {
        if (--it->ttl > 0) {
            ++it;
            continue;
        }
        if (JPABaseEmitter *emitter = dComIfGp_particle_getEmitter(it->key))
            emitter->becomeInvalidEmitter();
        it = g_fxLive.erase(it);
    }
}

fopAc_ac_c *ActorClassManager::findActor(fpc_ProcID id) const {
    if (!cr::mod::gameReady())
        return nullptr;
    fopAc_ac_c *actor = fopAcM_SearchByID(id);
    return (actor && fopAcM_GetName(actor) == fpcNm_LUA_ACTOR_e) ? actor : nullptr;
}

fpc_ProcID ActorClassManager::getId(fopAc_ac_c *actor) const {
    if (!actor || !cr::mod::gameReady() || !fopAc_IsActor(actor))
        return fpcM_ERROR_PROCESS_ID_e;
    const fpc_ProcID id = fopAcM_GetID(actor);
    return (fopAcM_SearchByID(id) == actor) ? id : fpcM_ERROR_PROCESS_ID_e;
}

bool ActorClassManager::deleteActor(fpc_ProcID id) {
    fopAc_ac_c *actor = findActor(id);
    if (actor != nullptr) {
        fopAcM_delete(actor);
        return true;
    }
    return false;
}

bool ActorClassManager::isLuaActor(fopAc_ac_c *actor) const {
    return actor && fopAc_IsActor(actor) && fopAcM_GetName(actor) == fpcNm_LUA_ACTOR_e;
}

bool ActorClassManager::isCarried(fopAc_ac_c *actor) const {
    return isLuaActor(actor) && fopAcM_checkCarryNow(actor) != 0;
}

bool ActorClassManager::getHitInfo(fopAc_ac_c *actor, LuaHitInfo &outHit) const {
    if (!isLuaActor(actor))
        return false;
    auto *luaActor = static_cast<daLuaActor_c *>(actor);
    if (!luaActor->mHasCyl || !luaActor->mCyl.ChkTgHit())
        return false;
    outHit.hitter = luaActor->mCyl.GetTgHitAc();
    cCcD_Obj *obj = luaActor->mCyl.GetTgHitObj();
    outHit.damage = obj ? obj->GetAtAtp() : 1;
    outHit.isHeavy = false;
    if (outHit.hitter && fopAcM_GetName(outHit.hitter) == fpcNm_ALINK_e) {
        switch (static_cast<daAlink_c *>(outHit.hitter)->mProcID) {
        case daAlink_c::PROC_CUT_FINISH_JUMP_UP:
        case daAlink_c::PROC_CUT_JUMP:
        case daAlink_c::PROC_CUT_TURN:
        case daAlink_c::PROC_CUT_TURN_MOVE:
        case daAlink_c::PROC_CUT_DOWN:
        case daAlink_c::PROC_CUT_HEAD:
        case daAlink_c::PROC_CUT_LARGE_JUMP:
            outHit.isHeavy = true;
            break;
        default:
            break;
        }
    }
    return true;
}

void ActorClassManager::setNpcLookTargets(std::vector<cXyz> targets) {
    gLookProxies = std::move(targets);
}

void ActorClassManager::setEnemyTargets(int mode, std::vector<cXyz> targets) {
    gTargetMode = mode;
    gTargetProxies = std::move(targets);
    if (gTargetMode != 0 && gTargetProxies.empty())
        gTargetMode = 0;
}

} // namespace cr::mod::api

namespace {

J3DModel *checkModel(lua_State *L, int index, const char *what) {
    void *p = cr::mod::lua::checkPointer(L, index, what);
    return static_cast<J3DModel *>(p);
}

J3DModel *createModelFromData(J3DModelData *data, u32 flags, u32 diff) {
    if (data == nullptr)
        return nullptr;

    bool warpMaterial = false;
    J3DTexture *tex = data->getTexture();
    if (tex != nullptr) {
        const int texNo = tex->getNum() - 1;
        if (texNo >= 0) {
            auto *warpTex = static_cast<ResTIMG *>(dComIfG_getObjectRes("Always", dRes_ID_ALWAYS_BTI_WARP_TEX_e));
            ResTIMG *timg = tex->getResTIMG(texNo);
            if (warpTex != nullptr && timg != nullptr &&
                reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(warpTex) + warpTex->imageOffset) ==
                    reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(timg) + timg->imageOffset))
                warpMaterial = true;
        }
    }

    if (warpMaterial) {
        dRes_info_c::onWarpMaterial(data);
        diff |= 0x2000400;
    }
    J3DModel *model = mDoExt_J3DModel__create(data, flags, diff | 0x11000084);
    if (warpMaterial)
        dRes_info_c::offWarpMaterial(data);
    return model;
}

void pushModel(lua_State *L, J3DModel *model) {
    if (model == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, model);
}

int modelCreate(lua_State *L) {
    J3DModel *src = checkModel(L, 1, "Model.create");
    const u32 flags = static_cast<u32>(luaL_optnumber(L, 2, 0x80000));
    const u32 diff = static_cast<u32>(luaL_optnumber(L, 3, 0));
    pushModel(L, src ? createModelFromData(src->getModelData(), flags, diff) : nullptr);
    return 1;
}

int modelFromRes(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.from_res");
    const char *arc = luaL_checkstring(L, 1);
    J3DModelData *data = nullptr;
    if (lua_type(L, 2) == LUA_TNUMBER)
        data = static_cast<J3DModelData *>(dComIfG_getObjectRes(arc, static_cast<int>(lua_tonumber(L, 2))));
    else
        data = static_cast<J3DModelData *>(dComIfG_getObjectRes(arc, luaL_checkstring(L, 2)));
    const u32 flags = static_cast<u32>(luaL_optnumber(L, 3, 0x80000));
    const u32 diff = static_cast<u32>(luaL_optnumber(L, 4, 0));
    pushModel(L, createModelFromData(data, flags, diff));
    return 1;
}

int modelLoadAlanm(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.load_alanm");
    auto *link = static_cast<daAlink_c *>(dComIfGp_getLinkPlayer());
    const u16 resIdx = static_cast<u16>(luaL_checkinteger(L, 1));
    const u32 bufSize = static_cast<u32>(luaL_checknumber(L, 2));
    const bool env = lua_toboolean(L, 3) != 0;
    const u32 diff = static_cast<u32>(luaL_optnumber(L, 4, 0));
    if (!link) {
        lua_pushnil(L);
        return 1;
    }
    J3DModelData *data = link->loadAramBmd(resIdx, bufSize);
    pushModel(L, createModelFromData(data, env ? 0 : 0x80000, diff));
    return 1;
}

int modelShapeMask(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.shape_mask");
    u32 lo = 0, hi = 0;
    if (m) {
        J3DModelData *data = m->getModelData();
        const int count = std::min<int>(data->getShapeNum(), 64);
        for (int i = 0; i < count; ++i) {
            if (!data->getShapeNodePointer(i)->checkFlag(J3DShpFlag_Visible)) {
                if (i < 32)
                    lo |= 1u << i;
                else
                    hi |= 1u << (i - 32);
            }
        }
    }
    lua_pushnumber(L, static_cast<double>(lo));
    lua_pushnumber(L, static_cast<double>(hi));
    return 2;
}

int modelSetShapeMask(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.set_shape_mask");
    const u32 lo = static_cast<u32>(luaL_checknumber(L, 2));
    const u32 hi = static_cast<u32>(luaL_checknumber(L, 3));
    if (!m)
        return 0;
    J3DModelData *data = m->getModelData();
    const int count = std::min<int>(data->getShapeNum(), 64);
    for (int i = 0; i < count; ++i) {
        const bool visible = i < 32 ? (lo >> i) & 1u : (hi >> (i - 32)) & 1u;
        J3DShape *shape = data->getShapeNodePointer(i);
        if (visible)
            shape->show();
        else
            shape->hide();
    }
    return 0;
}

int modelLinkFlags(lua_State *L) {
    auto *link = cr::mod::gameReady() ? static_cast<daAlink_c *>(dComIfGp_getLinkPlayer()) : nullptr;
    u32 flags = 0;
    if (link) {
        if (link->mClothesChangeWaitTimer != 0)
            flags |= 1u << 14;
        if (link->checkWolf()) {
            flags |= 1u << 13;
            if (dComIfGs_isEventBit(dSv_event_flag_c::M_011))
                flags |= 1u << 12;
        } else {
            if (link->checkSwordDraw())
                flags |= 1u << 0;
            if (link->checkShieldDraw())
                flags |= 1u << 1;
            if (link->checkWoodSwordEquip())
                flags |= 1u << 2;
            if (link->checkItemDraw())
                flags |= 1u << 3;
            if (link->checkEquipHeavyBoots())
                flags |= 1u << 4;
            if (link->checkNoResetFlg2(daPy_py_c::FLG2_UNK_1))
                flags |= 1u << 5;
            if (daPy_py_c::checkMasterSwordEquip())
                flags |= 1u << 9;
            if (daPy_py_c::checkCarvingWoodShieldEquip() || !link->checkShieldGet())
                flags |= 2u << 10;
            else if (daPy_py_c::checkShopWoodShieldEquip())
                flags |= 1u << 10;
            flags |= 1u << 8;
        }
    }
    lua_pushnumber(L, static_cast<double>(flags));
    return 1;
}

int modelData(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.data");
    if (m == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, m->getModelData());
    return 1;
}

int modelOf(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "Model.of_actor");
    J3DModel *model = nullptr;
    if (p && fopAc_IsActor(p)) {
        auto *actor = static_cast<fopAc_ac_c *>(p);
        model = fopAcM_GetName(actor) == fpcNm_ARROW_e ? *reinterpret_cast<J3DModel **>(reinterpret_cast<char *>(actor) + 0x658) : actor->model;
    }
    if (model == nullptr)
        lua_pushnil(L);
    else
        lua_pushlightuserdata(L, model);
    return 1;
}

int modelResOf(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.res_of");
    if (!m || !cr::mod::gameReady()) {
        lua_pushnil(L);
        return 1;
    }
    J3DModelData *data = m->getModelData();
    dRes_control_c &control = g_dComIfG_gameInfo.mResControl;
    for (int i = 0; i < 128; ++i) {
        dRes_info_c &info = control.mObjectInfo[i];
        if (info.getArchive() == nullptr || info.getCount() == 0)
            continue;
        const int num = info.getResNum();
        for (int j = 0; j < num; ++j) {
            if (info.getRes(j) == static_cast<void *>(data)) {
                lua_pushstring(L, info.getArchiveName());
                lua_pushinteger(L, j);
                return 2;
            }
        }
    }
    lua_pushnil(L);
    return 1;
}

std::unordered_map<std::string, std::unique_ptr<request_of_phase_process_class>> &arcRequests() {
    static std::unordered_map<std::string, std::unique_ptr<request_of_phase_process_class>> s;
    return s;
}

int modelArcRequest(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.arc_request");
    const char *name = luaL_checkstring(L, 1);
    auto &requests = arcRequests();
    auto it = requests.find(name);
    if (it == requests.end()) {
        auto phase = std::make_unique<request_of_phase_process_class>();
        std::memset(phase.get(), 0, sizeof(*phase));
        it = requests.emplace(name, std::move(phase)).first;
    }
    const int state = dComIfG_resLoad(it->second.get(), it->first.c_str());
    lua_pushboolean(L, state == cPhs_COMPLEATE_e);
    return 1;
}

int modelArcRelease(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    auto &requests = arcRequests();
    auto it = requests.find(name);
    if (it != requests.end()) {
        dComIfG_resDelete(it->second.get(), it->first.c_str());
        requests.erase(it);
    }
    return 0;
}

int modelLinkProps(lua_State *L) {
    auto *link = cr::mod::gameReady() ? static_cast<daAlink_c *>(dComIfGp_getLinkPlayer()) : nullptr;
    fopAc_ac_c *props[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    if (link) {
        props[0] = link->mItemAcKeep.getActor();
        props[1] = link->mGrabItemAcKeep.getActor();
        props[2] = link->mThrowBoomerangAcKeep.getActor();
        props[3] = reinterpret_cast<fopAc_ac_c *>(link->getSpinnerActor());
        props[4] = link->mCopyRodAcKeep.getActor();
    }
    for (int i = 0; i < 5; ++i) {
        if (props[i] != nullptr && fopAcM_SearchByID(fopAcM_GetID(props[i])) == props[i])
            lua_pushlightuserdata(L, props[i]);
        else
            lua_pushnil(L);
    }
    return 5;
}

}

namespace {

struct FxEvent {
    u32 key;
    u16 id;
    f32 pos[3];
    s16 rot[3];
    f32 scale[3];
    u8 alpha;
};

std::vector<FxEvent> g_fxQueue;
bool g_fxEmitting = false;

void fxCaptureKeyed(u32 key, u16 id, const cXyz *pos, const csXyz *rot, const cXyz *scale, u8 alpha);

void fxCapture(u16 id, const cXyz *pos, const csXyz *rot, const cXyz *scale, u8 alpha) {
    fxCaptureKeyed(0, id, pos, rot, scale, alpha);
}

void fxCaptureKeyed(u32 key, u16 id, const cXyz *pos, const csXyz *rot, const cXyz *scale, u8 alpha) {
    if (g_fxEmitting || g_fxQueue.size() >= 160)
        return;
    fopAc_ac_c *link = dComIfGp_getLinkPlayer();
    if (!link)
        return;
    const f32 dx = pos->x - link->current.pos.x;
    const f32 dy = pos->y - link->current.pos.y;
    const f32 dz = pos->z - link->current.pos.z;
    if (dx * dx + dy * dy + dz * dz > 500.0f * 500.0f)
        return;
    FxEvent e{};
    e.key = key;
    e.id = id;
    e.pos[0] = pos->x;
    e.pos[1] = pos->y;
    e.pos[2] = pos->z;
    if (rot) {
        e.rot[0] = rot->x;
        e.rot[1] = rot->y;
        e.rot[2] = rot->z;
    }
    e.scale[0] = scale ? scale->x : 1.0f;
    e.scale[1] = scale ? scale->y : 1.0f;
    e.scale[2] = scale ? scale->z : 1.0f;
    e.alpha = alpha;
    g_fxQueue.push_back(e);
}

int modelFxCapture(lua_State *L) {
    cr::mod::hooks::particle = lua_toboolean(L, 1) ? fxCapture : nullptr;
    cr::mod::hooks::particleKey = lua_toboolean(L, 1) ? fxCaptureKeyed : nullptr;
    if (!lua_toboolean(L, 1))
        g_fxQueue.clear();
    return 0;
}

int modelFxDrain(lua_State *L) {
    lua_createtable(L, static_cast<int>(g_fxQueue.size()), 0);
    int i = 1;
    for (const FxEvent &e : g_fxQueue) {
        lua_createtable(L, 12, 0);
        const double values[12] = {static_cast<double>(e.id), e.pos[0], e.pos[1], e.pos[2],
                                   static_cast<double>(e.rot[0]), static_cast<double>(e.rot[1]),
                                   static_cast<double>(e.rot[2]), e.scale[0], e.scale[1], e.scale[2],
                                   static_cast<double>(e.alpha), static_cast<double>(e.key)};
        for (int k = 0; k < 12; ++k) {
            lua_pushnumber(L, values[k]);
            lua_rawseti(L, -2, k + 1);
        }
        lua_rawseti(L, -2, i++);
    }
    g_fxQueue.clear();
    return 1;
}

int modelFxEmit(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.fx_emit");
    const u16 id = static_cast<u16>(luaL_checkinteger(L, 1));
    cXyz pos(static_cast<f32>(luaL_checknumber(L, 2)), static_cast<f32>(luaL_checknumber(L, 3)),
             static_cast<f32>(luaL_checknumber(L, 4)));
    csXyz rot(static_cast<s16>(luaL_optinteger(L, 5, 0)), static_cast<s16>(luaL_optinteger(L, 6, 0)),
              static_cast<s16>(luaL_optinteger(L, 7, 0)));
    cXyz scale(static_cast<f32>(luaL_optnumber(L, 8, 1.0)), static_cast<f32>(luaL_optnumber(L, 9, 1.0)),
               static_cast<f32>(luaL_optnumber(L, 10, 1.0)));
    const u8 alpha = static_cast<u8>(luaL_optinteger(L, 11, 255));
    const u32 senderKey = static_cast<u32>(luaL_optnumber(L, 12, 0));
    const u32 owner = static_cast<u32>(luaL_optnumber(L, 13, 0));

    g_fxEmitting = true;
    if (senderKey != 0) {
        const unsigned long long mapKey = (static_cast<unsigned long long>(owner) << 32) | senderKey;
        FxKeyed &entry = g_fxKeyed[mapKey];
        entry.localKey = dComIfGp_particle_set(entry.localKey, id, &pos, &rot, &scale, alpha, NULL, -1, NULL, NULL, NULL);
        entry.ttl = 14;
    } else {
        const u32 key = dComIfGp_particle_set(static_cast<u32>(0), id, &pos, &rot, &scale, alpha, NULL, -1, NULL, NULL, NULL);
        if (key != 0 && g_fxLive.size() < 128)
            g_fxLive.push_back({key, 90});
    }
    g_fxEmitting = false;
    return 0;
}

int modelLinkWarp(lua_State *L) {
    auto *link = cr::mod::gameReady() ? static_cast<daAlink_c *>(dComIfGp_getLinkPlayer()) : nullptr;
    const bool active = link && link->mProcID == daAlink_c::PROC_WARP;
    lua_pushinteger(L, active ? 1 : 0);
    lua_pushnumber(L, link ? link->field_0x3478 : 0.0f);
    lua_pushnumber(L, link ? link->field_0x347c : 0.0f);
    return 3;
}

std::unordered_map<J3DModelData *, bool> &warpStates() {
    static std::unordered_map<J3DModelData *, bool> s;
    return s;
}

int modelWarpSet(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.warp_set");
    if (!m)
        return 0;
    J3DModelData *data = m->getModelData();
    const bool active = lua_toboolean(L, 2) != 0;
    bool &on = warpStates()[data];
    if (active) {
        if (!on) {
            dRes_info_c::onWarpMaterial(data);
            on = true;
        }
        const cXyz pos(static_cast<f32>(luaL_optnumber(L, 3, 0.0)), static_cast<f32>(luaL_optnumber(L, 4, 0.0)),
                       static_cast<f32>(luaL_optnumber(L, 5, 0.0)));
        dRes_info_c::setWarpSRT(data, pos, static_cast<f32>(luaL_optnumber(L, 6, 0.0)),
                                static_cast<f32>(luaL_optnumber(L, 7, 0.0)));
    } else if (on) {
        dRes_info_c::offWarpMaterial(data);
        on = false;
    }
    return 0;
}

int modelLinkTev(lua_State *L) {
    auto *link = cr::mod::gameReady() ? static_cast<daAlink_c *>(dComIfGp_getLinkPlayer()) : nullptr;
    if (!link) {
        for (int i = 0; i < 6; ++i)
            lua_pushinteger(L, 0);
        return 6;
    }
    lua_pushinteger(L, link->tevStr.TevColor.r);
    lua_pushinteger(L, link->tevStr.TevColor.g);
    lua_pushinteger(L, link->tevStr.TevColor.b);
    int kr = link->tevStr.TevKColor.r, kg = link->tevStr.TevKColor.g, kb = link->tevStr.TevKColor.b;
    if (link->mDamageTimer != 0 && !link->checkMagicArmorNoDamage() && !link->checkFreezeDamage()) {
        const int t = link->mDamageTimer + link->mDamageColorTime;
        const auto &d = link->mpHIO->mDamage.m;
        int r, g, b;
        if (t > 32) {
            r = d.mDamageR0; g = d.mDamageG0; b = d.mDamageB0;
        } else if (t > 16) {
            r = d.mDamageR1; g = d.mDamageG1; b = d.mDamageB1;
        } else {
            r = d.mDamageR2; g = d.mDamageG2; b = d.mDamageB2;
        }
        const f32 k = fabsf(cM_ssin(t * 0x800));
        kr = static_cast<int>(r * k);
        kg = static_cast<int>(g * k);
        kb = static_cast<int>(b * k);
    }
    lua_pushinteger(L, kr);
    lua_pushinteger(L, kg);
    lua_pushinteger(L, kb);
    return 6;
}

struct WorldPropScan {
    fopAc_ac_c *origin;
    fopAc_ac_c *found[16];
    int count;
};

void *worldPropJudge(void *actorPtr, void *data) {
    auto *scan = static_cast<WorldPropScan *>(data);
    auto *actor = static_cast<fopAc_ac_c *>(actorPtr);
    if (scan->count >= 16 || actor == scan->origin)
        return nullptr;
    const s16 name = fopAcM_GetName(actor);
    const bool shared = name == fpcNm_NBOMB_e || name == fpcNm_ARROW_e;
    if (!shared && name != fpcNm_BOOMERANG_e && name != fpcNm_SPINNER_e)
        return nullptr;
    if (!shared && actor->model == nullptr)
        return nullptr;
    const f32 dx = actor->current.pos.x - scan->origin->current.pos.x;
    const f32 dy = actor->current.pos.y - scan->origin->current.pos.y;
    const f32 dz = actor->current.pos.z - scan->origin->current.pos.z;
    if (dx * dx + dy * dy + dz * dz > 2500.0f * 2500.0f)
        return nullptr;
    scan->found[scan->count++] = actor;
    return nullptr;
}

int modelWorldProps(lua_State *L) {
    lua_newtable(L);
    if (!cr::mod::gameReady())
        return 1;
    fopAc_ac_c *link = dComIfGp_getLinkPlayer();
    if (!link)
        return 1;
    WorldPropScan scan{link, {}, 0};
    fopAcIt_Judge(worldPropJudge, &scan);
    for (int i = 0; i < scan.count; ++i) {
        lua_pushlightuserdata(L, scan.found[i]);
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

struct HitEvent {
    u32 key;
    u32 atType;
    u8 atp;
    cXyz pos;
    bool fromPlayer;
};

std::vector<HitEvent> &hitEvents() {
    static std::vector<HitEvent> v;
    return v;
}

bool scanEligible(fopAc_ac_c *actor) {
    if (!actor || !fopAc_IsActor(actor))
        return false;
    const s16 name = fopAcM_GetName(actor);
    if (name == fpcNm_ALINK_e || name == fpcNm_MIDNA_e || name == fpcNm_LUA_ACTOR_e || name == fpcNm_NBOMB_e ||
        name == fpcNm_ARROW_e || name == fpcNm_BOOMERANG_e || name == fpcNm_SPINNER_e)
        return false;
    return actor->group != fopAc_PLAYER_e && actor->group != fopAc_ENV_e;
}

u32 actorKey(fopAc_ac_c *a) {
    u32 h = 2166136261u;
    auto mix = [&h](u32 v) {
        for (int i = 0; i < 4; ++i) {
            h ^= (v >> (i * 8)) & 0xFF;
            h *= 16777619u;
        }
    };
    mix(static_cast<u32>(static_cast<u16>(fopAcM_GetName(a))));
    mix(a->parameters);
    mix(static_cast<u32>(static_cast<s32>(std::lround(a->home.pos.x))));
    mix(static_cast<u32>(static_cast<s32>(std::lround(a->home.pos.y))));
    mix(static_cast<u32>(static_cast<s32>(std::lround(a->home.pos.z))));
    if (a->home.pos.x == 0.0f && a->home.pos.y == 0.0f && a->home.pos.z == 0.0f) {
        mix(static_cast<u32>(fopAcM_GetID(a)));
    }
    return h;
}

void hitCapture(fopAc_ac_c *tg, fopAc_ac_c *at, u32 atType, u8 atp, const cXyz *pos) {
    if (!scanEligible(tg) || !pos)
        return;
    auto &events = hitEvents();
    if (events.size() >= 64)
        return;
    const bool fromPlayer = at && fopAc_IsActor(at) && fopAcM_GetName(at) == fpcNm_ALINK_e;
    events.push_back({actorKey(tg), atType, atp, *pos, fromPlayer});
}

struct ActorScan {
    fopAc_ac_c *origin;
    f32 radius;
    struct Entry {
        fopAc_ac_c *actor;
        u32 key;
    };
    std::vector<Entry> found;
};

void *actorScanJudge(void *actorPtr, void *data) {
    auto *scan = static_cast<ActorScan *>(data);
    auto *actor = static_cast<fopAc_ac_c *>(actorPtr);
    if (actor == scan->origin || scan->found.size() >= 800 || !scanEligible(actor))
        return nullptr;
    const f32 dx = actor->current.pos.x - scan->origin->current.pos.x;
    const f32 dz = actor->current.pos.z - scan->origin->current.pos.z;
    if (dx * dx + dz * dz > scan->radius * scan->radius)
        return nullptr;
    scan->found.push_back({actor, actorKey(actor)});
    return nullptr;
}

int classScanActors(lua_State *L) {
    const f32 radius = static_cast<f32>(luaL_optnumber(L, 1, 9000.0));
    lua_newtable(L);
    if (!cr::mod::gameReady())
        return 1;
    fopAc_ac_c *link = dComIfGp_getLinkPlayer();
    if (!link)
        return 1;
    ActorScan scan{link, radius, {}};
    fopAcIt_Judge(actorScanJudge, &scan);
    std::unordered_map<u32, int> counts;
    for (const auto &e : scan.found)
        ++counts[e.key];
    int n = 0;
    for (const auto &e : scan.found) {
        if (counts[e.key] != 1)
            continue;
        fopAc_ac_c *a = e.actor;
        lua_pushlightuserdata(L, a);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, static_cast<double>(e.key));
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, a->current.pos.x);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, a->current.pos.y);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, a->current.pos.z);
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, a->shape_angle.y);
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, a->group);
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, fopAcM_GetProfName(a));
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, static_cast<double>(a->parameters));
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, a->health);
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

int classDrainHits(lua_State *L) {
    lua_newtable(L);
    auto &events = hitEvents();
    int n = 0;
    for (const auto &e : events) {
        lua_pushnumber(L, static_cast<double>(e.key));
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, static_cast<double>(e.atType));
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, e.atp);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, e.pos.x);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, e.pos.y);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, e.pos.z);
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, e.fromPlayer ? 1 : 0);
        lua_rawseti(L, -2, ++n);
    }
    events.clear();
    return 1;
}

struct HookStats {
    u32 execCalls = 0, drawCalls = 0, npcSwapExec = 0, npcSwapDraw = 0, enemySwap = 0, npcMotion = 0, morfApplied = 0, baseApplied = 0, poseApplied = 0, entryCalls = 0;
};
HookStats gStats;
bool gInDraw = false;
fopAc_ac_c *gExecActor = nullptr;
int gMorfIdx = 0;
int gBaseIdx = 0;
bool gSwapped = false;
cXyz gSavedPos, gSavedAtt, gSavedEye;

void trySwap(fopAc_ac_c *a) {
    if (gSwapped || !scanEligible(a))
        return;
    const bool npc = a->group == fopAc_NPC_e;
    const bool enemy = a->group == fopAc_ENEMY_e || (a->attention_info.flags & fopAc_AttnFlag_BATTLE_e);
    if (!npc && !enemy)
        return;
    const std::vector<cXyz> &pool = npc ? gLookProxies : gTargetProxies;
    if (pool.empty() || (!npc && gTargetMode == 0))
        return;
    fopAc_ac_c *link = dComIfGp_getLinkPlayer();
    if (!link || link == a)
        return;
    const cXyz *best = &pool[0];
    if (npc || gTargetMode == 1) {
        auto d2 = [&](const cXyz &p) {
            const f32 dx = p.x - a->current.pos.x;
            const f32 dz = p.z - a->current.pos.z;
            return dx * dx + dz * dz;
        };
        f32 bestD = d2(link->current.pos);
        best = nullptr;
        for (const cXyz &t : pool) {
            const f32 d = d2(t);
            if (d < bestD) {
                bestD = d;
                best = &t;
            }
        }
        if (!best)
            return;
    }
    if (npc) {
        if (gInDraw)
            ++gStats.npcSwapDraw;
        else
            ++gStats.npcSwapExec;
    } else {
        ++gStats.enemySwap;
    }
    gSavedPos = link->current.pos;
    gSavedAtt = link->attention_info.position;
    gSavedEye = link->eyePos;
    const cXyz attOff = gSavedAtt - gSavedPos;
    const cXyz eyeOff = gSavedEye - gSavedPos;
    link->current.pos = *best;
    link->attention_info.position = *best + attOff;
    link->eyePos = *best + eyeOff;
    gSwapped = true;
}

void applyXform(fopAc_ac_c *a);
double nowSeconds();

void preExecHook(fopAc_ac_c *a) {
    ++gStats.execCalls;
    gInDraw = false;
    gExecActor = a;
    gMorfIdx = 0;
    gBaseIdx = 0;
    applyXform(a);
    trySwap(a);
}

void restoreSwap();

void postExecHook(fopAc_ac_c *) {
    gExecActor = nullptr;
    restoreSwap();
}

void restoreSwap() {
    if (!gSwapped)
        return;
    gSwapped = false;
    fopAc_ac_c *link = dComIfGp_getLinkPlayer();
    if (!link)
        return;
    link->current.pos = gSavedPos;
    link->attention_info.position = gSavedAtt;
    link->eyePos = gSavedEye;
}

int classHookStats(lua_State *L) {
    const u32 v[] = {gStats.execCalls, gStats.drawCalls, gStats.npcSwapExec, gStats.npcSwapDraw, gStats.enemySwap,
                     gStats.morfApplied, gStats.baseApplied, gStats.poseApplied, gStats.entryCalls, gStats.npcMotion};
    for (u32 x : v)
        lua_pushnumber(L, static_cast<double>(x));
    return 10;
}

int classSetNpcLookTargets(lua_State *L) {
    std::vector<cXyz> targets;
    const int n = lua_gettop(L);
    for (int i = 1; i + 2 <= n; i += 3) {
        targets.emplace_back(static_cast<f32>(luaL_checknumber(L, i)), static_cast<f32>(luaL_checknumber(L, i + 1)),
                             static_cast<f32>(luaL_checknumber(L, i + 2)));
    }
    cr::mod::api::ActorClassManager::instance().setNpcLookTargets(std::move(targets));
    return 0;
}

int classSetEnemyTargets(lua_State *L) {
    const int mode = static_cast<int>(luaL_checkinteger(L, 1));
    std::vector<cXyz> targets;
    const int n = lua_gettop(L);
    for (int i = 2; i + 2 <= n; i += 3) {
        targets.emplace_back(static_cast<f32>(luaL_checknumber(L, i)), static_cast<f32>(luaL_checknumber(L, i + 1)),
                             static_cast<f32>(luaL_checknumber(L, i + 2)));
    }
    cr::mod::api::ActorClassManager::instance().setEnemyTargets(mode, std::move(targets));
    return 0;
}

constexpr int kSwBits = 192;
constexpr int kItemBits = 160;
constexpr int kTboxBits = 64;
constexpr int kFlagWords = (kSwBits + kItemBits + kTboxBits) / 32;

int classStageFlagsGet(lua_State *L) {
    const int room = static_cast<int>(luaL_checkinteger(L, 1));
    u32 words[kFlagWords] = {};
    if (cr::mod::gameReady()) {
        for (int i = 0; i < kSwBits; ++i)
            if (dComIfGs_isSwitch(i, room))
                words[i / 32] |= 1u << (i % 32);
        for (int i = 0; i < kItemBits; ++i)
            if (dComIfGs_isItem(i, room))
                words[(kSwBits + i) / 32] |= 1u << (i % 32);
        for (int i = 0; i < kTboxBits; ++i)
            if (dComIfGs_isTbox(i))
                words[(kSwBits + kItemBits + i) / 32] |= 1u << (i % 32);
    }
    for (int i = 0; i < kFlagWords; ++i)
        lua_pushnumber(L, static_cast<double>(words[i]));
    return kFlagWords;
}

int classStageFlagsSet(lua_State *L) {
    const int room = static_cast<int>(luaL_checkinteger(L, 1));
    if (!cr::mod::gameReady())
        return 0;
    u32 words[kFlagWords];
    for (int i = 0; i < kFlagWords; ++i)
        words[i] = static_cast<u32>(luaL_checknumber(L, 2 + i));
    for (int i = 0; i < kSwBits; ++i)
        if ((words[i / 32] >> (i % 32) & 1u) && !dComIfGs_isSwitch(i, room))
            dComIfGs_onSwitch(i, room);
    for (int i = 0; i < kItemBits; ++i)
        if ((words[(kSwBits + i) / 32] >> (i % 32) & 1u) && !dComIfGs_isItem(i, room))
            dComIfGs_onItem(i, room);
    for (int i = 0; i < kTboxBits; ++i)
        if ((words[(kSwBits + kItemBits + i) / 32] >> (i % 32) & 1u) && !dComIfGs_isTbox(i))
            dComIfGs_onTbox(i);
    return 0;
}

int classRemoveActor(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.world_delete");
    bool done = false;
    if (p && cr::mod::gameReady() && fopAc_IsActor(p)) {
        auto *actor = static_cast<fopAc_ac_c *>(p);
        if (scanEligible(actor) && fopAcM_SearchByID(fopAcM_GetID(actor)) == actor) {
            fopAcM_delete(actor);
            done = true;
        }
    }
    lua_pushboolean(L, done);
    return 1;
}

int classInjectHit(lua_State *L) {
    PendingInject inj;
    inj.pos.set(static_cast<f32>(luaL_checknumber(L, 1)), static_cast<f32>(luaL_checknumber(L, 2)),
                static_cast<f32>(luaL_checknumber(L, 3)));
    inj.atType = static_cast<u32>(luaL_checknumber(L, 4));
    inj.atp = static_cast<u8>(luaL_optinteger(L, 5, 1));
    auto &queue = pendingInjects();
    if (queue.size() < 16)
        queue.push_back(inj);
    return 0;
}

void setHitCaptureHook(bool on) {
    cr::mod::hooks::hit = on ? hitCapture : nullptr;
    if (!on)
        hitEvents().clear();
}

int classCaptureHits(lua_State *L) {
    cr::mod::api::ActorClassManager::instance().enableHitCapture(lua_toboolean(L, 1) != 0);
    return 0;
}


struct MorfSeen {
    mDoExt_morf_c *morf;
    u32 stamp;
};

struct AnimFollow {
    u32 hash;
    u16 idx;
    f32 frame;
    f32 rate;
    s16 start;
    s16 end;
    u8 attr;
    u32 stamp;
};

constexpr int kMorfSlots = 3;

struct ActorMorfs {
    MorfSeen seen[kMorfSlots] = {};
    AnimFollow follow[kMorfSlots] = {};
    bool hasFollow[kMorfSlots] = {};
};

std::unordered_map<fopAc_ac_c *, ActorMorfs> &actorMorfs() {
    static std::unordered_map<fopAc_ac_c *, ActorMorfs> m;
    return m;
}


u32 nameHash(const char *s) {
    u32 h = 2166136261u;
    for (; *s; ++s) {
        h ^= static_cast<u8>(*s);
        h *= 16777619u;
    }
    return h;
}

template <typename F>
void forEachResInfo(F &&fn) {
    auto &rc = g_dComIfG_gameInfo.mResControl;
    for (auto &info : rc.mObjectInfo) {
        if (info.getArchive() != nullptr && info.getArchiveName()[0] != 0 && fn(info))
            return;
    }
    for (auto &info : rc.mStageInfo) {
        if (info.getArchive() != nullptr && info.getArchiveName()[0] != 0 && fn(info))
            return;
    }
}

void *resolveAnim(u32 hash, u16 idx) {
    void *found = nullptr;
    forEachResInfo([&](dRes_info_c &info) {
        if (nameHash(info.getArchiveName()) != hash)
            return false;
        if (idx < info.getResNum())
            found = info.getRes(idx);
        return found != nullptr;
    });
    return found;
}

f32 elapsedFrames(u32 now, u32 stamp) {
    return static_cast<f32>(now - stamp) * DELTA_TIME;
}

bool identifyAnim(void *anm, u32 &hash, u16 &idx) {
    static std::unordered_map<void *, std::pair<u32, u32>> cache;
    auto it = cache.find(anm);
    if (it != cache.end()) {
        if (it->second.second == 0xFFFFFFFFu) {
            if (elapsedFrames(g_Counter.mCounter0, it->second.first) < 300.0f)
                return false;
            cache.erase(it);
        } else {
            hash = it->second.first;
            idx = static_cast<u16>(it->second.second);
            return true;
        }
    }
    bool ok = false;
    forEachResInfo([&](dRes_info_c &info) {
        const int n = info.getResNum();
        for (int i = 0; i < n; ++i) {
            if (info.getRes(i) == anm) {
                hash = nameHash(info.getArchiveName());
                idx = static_cast<u16>(i);
                ok = true;
                return true;
            }
        }
        return false;
    });
    if (ok)
        cache[anm] = {hash, idx};
    else
        cache[anm] = {g_Counter.mCounter0, 0xFFFFFFFFu};
    return ok;
}

void morfHook(mDoExt_morf_c *morf) {
    if (!gExecActor || !morf->mpModel || gMorfIdx >= kMorfSlots)
        return;
    const int slot = gMorfIdx++;
    const u32 now = g_Counter.mCounter0;
    ActorMorfs &am = actorMorfs()[gExecActor];
    am.seen[slot] = {morf, now};
    if (!am.hasFollow[slot])
        return;
    AnimFollow &f = am.follow[slot];
    if (elapsedFrames(now, f.stamp) > 45.0f) {
        am.hasFollow[slot] = false;
        return;
    }
    void *anm = resolveAnim(f.hash, f.idx);
    if (!anm)
        return;
    const f32 elapsed = elapsedFrames(now, f.stamp);
    f32 expected = f.frame + f.rate * elapsed;
    const f32 span = static_cast<f32>(f.end - f.start);
    if (span > 0.0f && f.attr != 0) {
        while (expected >= f.end)
            expected -= span;
    } else if (expected > f.end) {
        expected = f.end;
    }
    if (morf->mpAnm != anm) {
        morf->mpAnm = static_cast<J3DAnmTransform *>(anm);
        morf->mFrameCtrl.reset();
        morf->mFrameCtrl.setStart(f.start);
        morf->mFrameCtrl.setEnd(f.end);
        morf->mFrameCtrl.setLoop(f.start);
        morf->mFrameCtrl.setFrame(expected);
        morf->mCurMorf = 1.0f;
    }
    morf->mFrameCtrl.setAttribute(f.attr);
    morf->mFrameCtrl.setRate(f.rate);
    if (morf->mFrameCtrl.getEnd() != f.end)
        morf->mFrameCtrl.setEnd(f.end);
    if (std::fabs(morf->mFrameCtrl.getFrame() - expected) > 2.0f)
        morf->mFrameCtrl.setFrame(expected);
    ++gStats.morfApplied;
}

int classAnimState(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.anim_get");
    const int slot = static_cast<int>(luaL_optinteger(L, 2, 0));
    if (!p || slot < 0 || slot >= kMorfSlots || !fopAc_IsActor(p))
        return 0;
    auto &all = actorMorfs();
    auto it = all.find(static_cast<fopAc_ac_c *>(p));
    if (it == all.end())
        return 0;
    const MorfSeen &seen = it->second.seen[slot];
    if (!seen.morf || g_Counter.mCounter0 - seen.stamp > 3)
        return 0;
    mDoExt_morf_c *morf = seen.morf;
    if (!morf->mpAnm)
        return 0;
    u32 hash;
    u16 idx;
    if (!identifyAnim(morf->mpAnm, hash, idx))
        return 0;
    lua_pushnumber(L, static_cast<double>(hash));
    lua_pushinteger(L, idx);
    lua_pushnumber(L, morf->mFrameCtrl.getFrame());
    lua_pushnumber(L, morf->mFrameCtrl.getRate());
    lua_pushinteger(L, morf->mFrameCtrl.getStart());
    lua_pushinteger(L, morf->mFrameCtrl.getEnd());
    lua_pushinteger(L, morf->mFrameCtrl.getAttribute());
    return 7;
}

int classAnimDrive(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.anim_follow");
    const int slot = static_cast<int>(luaL_checkinteger(L, 2));
    if (!p || slot < 0 || slot >= kMorfSlots || !fopAc_IsActor(p))
        return 0;
    AnimFollow f;
    f.hash = static_cast<u32>(luaL_checknumber(L, 3));
    f.idx = static_cast<u16>(luaL_checkinteger(L, 4));
    f.frame = static_cast<f32>(luaL_checknumber(L, 5));
    f.rate = static_cast<f32>(luaL_checknumber(L, 6));
    f.start = static_cast<s16>(luaL_checkinteger(L, 7));
    f.end = static_cast<s16>(luaL_checkinteger(L, 8));
    f.attr = static_cast<u8>(luaL_checkinteger(L, 9));
    f.stamp = g_Counter.mCounter0;
    ActorMorfs &am = actorMorfs()[static_cast<fopAc_ac_c *>(p)];
    am.follow[slot] = f;
    am.hasFollow[slot] = true;
    return 0;
}

constexpr int kBaseSlots = 8;

struct BaseSeen {
    J3DFrameCtrl *ctrl;
    u32 stamp;
};

struct BaseFollow {
    f32 frame;
    f32 rate;
    s16 start;
    s16 end;
    u8 attr;
    u32 stamp;
    bool active;
};

struct ActorBases {
    BaseSeen seen[kBaseSlots] = {};
    BaseFollow follow[kBaseSlots] = {};
};

std::unordered_map<fopAc_ac_c *, ActorBases> &actorBases() {
    static std::unordered_map<fopAc_ac_c *, ActorBases> m;
    return m;
}

void baseAnmHook(mDoExt_baseAnm *anm) {
    if (!gExecActor || gBaseIdx >= kBaseSlots)
        return;
    const int slot = gBaseIdx++;
    const u32 now = g_Counter.mCounter0;
    J3DFrameCtrl *ctrl = anm->getFrameCtrl();
    ActorBases &ab = actorBases()[gExecActor];
    ab.seen[slot] = {ctrl, now};
    BaseFollow &f = ab.follow[slot];
    if (!f.active)
        return;
    if (elapsedFrames(now, f.stamp) > 45.0f) {
        f.active = false;
        return;
    }
    if (ctrl->getStart() != f.start || ctrl->getEnd() != f.end)
        return;
    f32 expected = f.frame + f.rate * elapsedFrames(now, f.stamp);
    const f32 span = static_cast<f32>(f.end - f.start);
    if (span > 0.0f && f.attr != 0) {
        while (expected >= f.end)
            expected -= span;
    } else if (expected > f.end) {
        expected = f.end;
    }
    ctrl->setAttribute(f.attr);
    ctrl->setRate(f.rate);
    if (std::fabs(ctrl->getFrame() - expected) > 1.5f)
        ctrl->setFrame(expected);
    ++gStats.baseApplied;
}

int classAuxAnimStates(lua_State *L) {
    lua_newtable(L);
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.anim2_all");
    if (!p || !fopAc_IsActor(p))
        return 1;
    auto &all = actorBases();
    auto it = all.find(static_cast<fopAc_ac_c *>(p));
    if (it == all.end())
        return 1;
    int n = 0;
    for (int i = 0; i < kBaseSlots; ++i) {
        const BaseSeen &s = it->second.seen[i];
        if (!s.ctrl || g_Counter.mCounter0 - s.stamp > 3)
            continue;
        lua_pushinteger(L, i);
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, s.ctrl->getFrame());
        lua_rawseti(L, -2, ++n);
        lua_pushnumber(L, s.ctrl->getRate());
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, s.ctrl->getStart());
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, s.ctrl->getEnd());
        lua_rawseti(L, -2, ++n);
        lua_pushinteger(L, s.ctrl->getAttribute());
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

int classAuxAnimDrive(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.anim2_follow");
    const int slot = static_cast<int>(luaL_checkinteger(L, 2));
    if (!p || slot < 0 || slot >= kBaseSlots || !fopAc_IsActor(p))
        return 0;
    BaseFollow f;
    f.frame = static_cast<f32>(luaL_checknumber(L, 3));
    f.rate = static_cast<f32>(luaL_checknumber(L, 4));
    f.start = static_cast<s16>(luaL_checkinteger(L, 5));
    f.end = static_cast<s16>(luaL_checkinteger(L, 6));
    f.attr = static_cast<u8>(luaL_checkinteger(L, 7));
    f.stamp = g_Counter.mCounter0;
    f.active = true;
    actorBases()[static_cast<fopAc_ac_c *>(p)].follow[slot] = f;
    return 0;
}

int classEventPartners(lua_State *L) {
    int n = 0;
    if (cr::mod::gameReady() && dComIfGp_event_runCheck()) {
        fopAc_ac_c *cands[2] = {dComIfGp_event_getPt1(), dComIfGp_event_getPt2()};
        for (fopAc_ac_c *a : cands) {
            if (a && fopAc_IsActor(a) && fopAcM_GetName(a) != fpcNm_ALINK_e && fopAcM_GetName(a) != fpcNm_LUA_ACTOR_e) {
                lua_pushlightuserdata(L, a);
                ++n;
            }
        }
    }
    return n;
}

bool isNpcT(fopAc_ac_c *a) {
    switch (fopAcM_GetName(a)) {
    case fpcNm_NPC_ARU_e:
    case fpcNm_NPC_BANS_e:
    case fpcNm_NPC_BESU_e:
    case fpcNm_NPC_BLUENS_e:
    case fpcNm_NPC_BOU_e:
    case fpcNm_NPC_CLERKA_e:
    case fpcNm_NPC_CLERKB_e:
    case fpcNm_NPC_CLERKT_e:
    case fpcNm_NPC_DOC_e:
    case fpcNm_NPC_FAIRY_e:
    case fpcNm_NPC_FAIRY_SEIREI_e:
    case fpcNm_NPC_GND_e:
    case fpcNm_NPC_GRA_e:
    case fpcNm_NPC_GRMC_e:
    case fpcNm_NPC_GRM_e:
    case fpcNm_NPC_GWOLF_e:
    case fpcNm_NPC_HANJO_e:
    case fpcNm_NPC_HOZ_e:
    case fpcNm_NPC_JAGAR_e:
    case fpcNm_NPC_KAKASHI_e:
    case fpcNm_NPC_KKRI_e:
    case fpcNm_NPC_KN_e:
    case fpcNm_NPC_KNJ_e:
    case fpcNm_NPC_KOLINB_e:
    case fpcNm_NPC_KOLIN_e:
    case fpcNm_NPC_KYURY_e:
    case fpcNm_NPC_LEN_e:
    case fpcNm_NPC_LUD_e:
    case fpcNm_NPC_MARO_e:
    case fpcNm_NPC_MIDP_e:
    case fpcNm_NPC_MOI_e:
    case fpcNm_NPC_PACHI_BESU_e:
    case fpcNm_NPC_PACHI_MARO_e:
    case fpcNm_NPC_PACHI_TARO_e:
    case fpcNm_NPC_POST_e:
    case fpcNm_NPC_POUYA_e:
    case fpcNm_NPC_RACA_e:
    case fpcNm_NPC_SARU_e:
    case fpcNm_NPC_SEIB_e:
    case fpcNm_NPC_SEIC_e:
    case fpcNm_NPC_SEID_e:
    case fpcNm_NPC_SEIRA_e:
    case fpcNm_NPC_SEIREI_e:
    case fpcNm_NPC_SERA2_e:
    case fpcNm_NPC_SHAMAN_e:
    case fpcNm_NPC_SOLA_e:
    case fpcNm_NPC_TARO_e:
    case fpcNm_NPC_TKJ_e:
    case fpcNm_NPC_TOBY_e:
    case fpcNm_NPC_URI_e:
    case fpcNm_NPC_YAMID_e:
    case fpcNm_NPC_YAMIS_e:
    case fpcNm_NPC_YAMIT_e:
    case fpcNm_NPC_YELIA_e:
    case fpcNm_NPC_YKM_e:
    case fpcNm_NPC_YKW_e:
    case fpcNm_NPC_ZANB_e:
    case fpcNm_NPC_ZANT_e:
    case fpcNm_NPC_ZELDA_e:
    case fpcNm_NPC_ZELR_e:
    case fpcNm_NPC_ZELRO_e:
    case fpcNm_PERU_e:
        return true;
    default:
        return false;
    }
}

struct NpcMotionFollow {
    int motion;
    int face;
    u32 stamp;
};

std::unordered_map<fopAc_ac_c *, NpcMotionFollow> &npcFollows() {
    static std::unordered_map<fopAc_ac_c *, NpcMotionFollow> m;
    return m;
}

void npcMotionHook(daNpcT_MotionSeqMngr_c *mgr) {
    if (!gExecActor || !isNpcT(gExecActor))
        return;
    auto it = npcFollows().find(gExecActor);
    if (it == npcFollows().end() || elapsedFrames(g_Counter.mCounter0, it->second.stamp) > 45.0f)
        return;
    auto *npc = static_cast<daNpcT_c *>(gExecActor);
    int target;
    if (mgr == &npc->mMotionSeqMngr)
        target = it->second.motion;
    else if (mgr == &npc->mFaceMotionSeqMngr)
        target = it->second.face;
    else
        return;
    if (target < 0 || mgr->getNo() == target)
        return;
    const int offset = mgr->getOffset();
    mgr->setNo(target - offset, 4.0f, FALSE, offset);
    ++gStats.npcMotion;
}

int classNpcMotionState(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.npc_motion_get");
    if (!p || !fopAc_IsActor(p) || !isNpcT(static_cast<fopAc_ac_c *>(p)))
        return 0;
    auto *npc = static_cast<daNpcT_c *>(static_cast<fopAc_ac_c *>(p));
    lua_pushinteger(L, npc->mMotionSeqMngr.getNo());
    lua_pushinteger(L, npc->mFaceMotionSeqMngr.getNo());
    return 2;
}

int classNpcMotionDrive(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.npc_motion_follow");
    if (!p || !fopAc_IsActor(p) || !isNpcT(static_cast<fopAc_ac_c *>(p)))
        return 0;
    npcFollows()[static_cast<fopAc_ac_c *>(p)] = {static_cast<int>(luaL_checkinteger(L, 2)),
                                                  static_cast<int>(luaL_checkinteger(L, 3)), g_Counter.mCounter0};
    return 0;
}

struct XformFollow {
    f32 x, y, z;
    s16 ang;
    f32 vx, vy, vz;
    double t;
};

std::unordered_map<fopAc_ac_c *, XformFollow> &xformFollows() {
    static std::unordered_map<fopAc_ac_c *, XformFollow> m;
    return m;
}

void applyXform(fopAc_ac_c *a) {
    auto &all = xformFollows();
    auto it = all.find(a);
    if (it == all.end())
        return;
    const XformFollow &f = it->second;
    const double now = nowSeconds();
    if (now - f.t > 1.5) {
        all.erase(it);
        return;
    }
    const f32 lead = static_cast<f32>(std::clamp(now - f.t, 0.0, 0.12));
    const f32 tx = f.x + f.vx * lead, ty = f.y + f.vy * lead, tz = f.z + f.vz * lead;
    cXyz &cur = a->current.pos;
    const f32 dist = std::fabs(tx - cur.x) + std::fabs(ty - cur.y) + std::fabs(tz - cur.z);
    const f32 k = dist > 400.0f ? 1.0f : 0.35f;
    cur.x += (tx - cur.x) * k;
    cur.y += (ty - cur.y) * k;
    cur.z += (tz - cur.z) * k;
    a->old.pos = cur;
    a->speed.x = f.vx / 30.0f;
    a->speed.y = 0.0f;
    a->speed.z = f.vz / 30.0f;
    a->speedF = std::sqrt(a->speed.x * a->speed.x + a->speed.z * a->speed.z);
    const s16 diff = static_cast<s16>(f.ang - a->current.angle.y);
    const s16 ang = static_cast<s16>(a->current.angle.y + static_cast<s16>(diff * 0.5f));
    a->current.angle.y = ang;
    a->shape_angle.y = ang;
}

int classTransformDrive(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.xform_follow");
    if (!p || !fopAc_IsActor(p))
        return 0;
    XformFollow f;
    f.x = static_cast<f32>(luaL_checknumber(L, 2));
    f.y = static_cast<f32>(luaL_checknumber(L, 3));
    f.z = static_cast<f32>(luaL_checknumber(L, 4));
    f.ang = static_cast<s16>(luaL_checkinteger(L, 5));
    f.vx = static_cast<f32>(luaL_optnumber(L, 6, 0.0));
    f.vy = static_cast<f32>(luaL_optnumber(L, 7, 0.0));
    f.vz = static_cast<f32>(luaL_optnumber(L, 8, 0.0));
    f.t = nowSeconds();
    xformFollows()[static_cast<fopAc_ac_c *>(p)] = f;
    return 0;
}

void postExecHook(fopAc_ac_c *a);

constexpr int kPoseSlots = 2;

struct PoseFollow {
    std::vector<f32> m;
    std::vector<f32> prev;
    double curT = 0.0;
    double prevT = 0.0;
    u32 stamp = 0;
    bool active = false;
};

double nowSeconds() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

struct ActorPose {
    J3DModel *model[kPoseSlots] = {};
    u32 seen[kPoseSlots] = {};
    PoseFollow follow[kPoseSlots];
};

std::unordered_map<fopAc_ac_c *, ActorPose> &actorPoses() {
    static std::unordered_map<fopAc_ac_c *, ActorPose> m;
    return m;
}

fopAc_ac_c *gDrawActor = nullptr;
int gModelIdx = 0;
int gBckIdx = 0;

void preDrawHook(fopAc_ac_c *a) {
    ++gStats.drawCalls;
    gInDraw = true;
    gDrawActor = a;
    gModelIdx = 0;
    gBckIdx = 0;
    trySwap(a);
}

void postDrawHook(fopAc_ac_c *) {
    gDrawActor = nullptr;
    restoreSwap();
}

void applyPose(J3DModel *model, PoseFollow &f, u32 now) {
    if (!f.active)
        return;
    if (elapsedFrames(now, f.stamp) > 45.0f) {
        f.active = false;
        return;
    }
    const int n = model->getModelData()->getJointNum();
    if (static_cast<int>(f.m.size()) != n * 12)
        return;
    f32 alpha = 1.0f;
    const bool blend = f.prev.size() == f.m.size() && f.curT > f.prevT;
    if (blend) {
        const double render = nowSeconds() - 0.1;
        alpha = static_cast<f32>((render - f.prevT) / (f.curT - f.prevT));
        alpha = std::clamp(alpha, 0.0f, 1.0f);
    }
    for (int j = 0; j < n; ++j) {
        MtxP mtx = model->getAnmMtx(j);
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 4; ++k) {
                const int i = j * 12 + r * 4 + k;
                mtx[r][k] = blend ? f.prev[i] + (f.m[i] - f.prev[i]) * alpha : f.m[i];
            }
    }
    model->calcWeightEnvelopeMtx();
    ++gStats.poseApplied;
}

void modelSeen(J3DModel *model, bool afterCalc) {
    if (!gDrawActor)
        return;
    const u32 now = g_Counter.mCounter0;
    ActorPose &ap = actorPoses()[gDrawActor];
    int slot = -1;
    for (int i = 0; i < gModelIdx && i < kPoseSlots; ++i)
        if (ap.model[i] == model && ap.seen[i] == now)
            slot = i;
    if (slot < 0) {
        if (gModelIdx >= kPoseSlots)
            return;
        slot = gModelIdx++;
    }
    ap.model[slot] = model;
    ap.seen[slot] = now;
    if (afterCalc)
        applyPose(model, ap.follow[slot], now);
}

void modelEntryHook(J3DModel *model) {
    ++gStats.entryCalls;
    modelSeen(model, true);
}

void modelCalcHook(J3DModel *model) {
    modelSeen(model, true);
}

void bckEntryHook(mDoExt_bckAnm *anm, f32 *frame) {
    if (!gDrawActor || gBckIdx >= kBaseSlots)
        return;
    const int slot = gBckIdx++;
    auto it = actorBases().find(gDrawActor);
    if (it == actorBases().end())
        return;
    BaseFollow &f = it->second.follow[slot];
    const u32 now = g_Counter.mCounter0;
    if (!f.active || elapsedFrames(now, f.stamp) > 45.0f)
        return;
    f32 expected = f.frame + f.rate * elapsedFrames(now, f.stamp);
    const f32 span = static_cast<f32>(f.end - f.start);
    if (span > 0.0f && f.attr != 0) {
        while (expected >= f.end)
            expected -= span;
    } else if (expected > f.end) {
        expected = f.end;
    }
    *frame = expected;
    anm->getFrameCtrl()->setFrame(expected);
    ++gStats.baseApplied;
}

int classPoseState(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.pose_get");
    const int slot = static_cast<int>(luaL_optinteger(L, 2, 0));
    const u32 lastHash = static_cast<u32>(luaL_optnumber(L, 3, 0));
    const int maxJoints = static_cast<int>(luaL_optinteger(L, 4, 24));
    if (!p || slot < 0 || slot >= kPoseSlots || !fopAc_IsActor(p))
        return 0;
    auto &all = actorPoses();
    auto it = all.find(static_cast<fopAc_ac_c *>(p));
    if (it == all.end())
        return 0;
    ActorPose &ap = it->second;
    if (!ap.model[slot] || g_Counter.mCounter0 - ap.seen[slot] > 3)
        return 0;
    J3DModel *model = ap.model[slot];
    const int n = model->getModelData()->getJointNum();
    if (n <= 0 || n > maxJoints)
        return 0;
    u32 h = 2166136261u;
    for (int j = 0; j < n; ++j) {
        MtxP mtx = model->getAnmMtx(j);
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 4; ++k) {
                h ^= static_cast<u32>(static_cast<s32>(mtx[r][k] * 32.0f));
                h *= 16777619u;
            }
    }
    if (h == lastHash)
        return 0;
    lua_pushnumber(L, static_cast<double>(h));
    lua_pushinteger(L, n);
    lua_createtable(L, n * 12, 0);
    int idx = 0;
    for (int j = 0; j < n; ++j) {
        MtxP mtx = model->getAnmMtx(j);
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 4; ++k) {
                lua_pushnumber(L, mtx[r][k]);
                lua_rawseti(L, -2, ++idx);
            }
    }
    return 3;
}

int classPoseDrive(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.pose_follow");
    const int slot = static_cast<int>(luaL_checkinteger(L, 2));
    if (!p || slot < 0 || slot >= kPoseSlots || !fopAc_IsActor(p))
        return 0;
    luaL_checktype(L, 3, LUA_TTABLE);
    const int n = lua_objlen(L, 3);
    PoseFollow &f = actorPoses()[static_cast<fopAc_ac_c *>(p)].follow[slot];
    if (f.active && static_cast<int>(f.m.size()) == n) {
        f.prev = f.m;
        f.prevT = f.curT;
    } else {
        f.prev.clear();
        f.m.resize(n);
    }
    f.curT = nowSeconds();
    if (static_cast<int>(f.m.size()) != n)
        f.m.resize(n);
    for (int i = 0; i < n; ++i) {
        lua_rawgeti(L, 3, i + 1);
        f.m[i] = static_cast<f32>(lua_tonumber(L, -1));
        lua_pop(L, 1);
    }
    f.stamp = g_Counter.mCounter0;
    f.active = true;
    return 0;
}


void setAnimCaptureHooks(bool on) {
    cr::mod::hooks::morf = on ? morfHook : nullptr;
    cr::mod::hooks::baseAnm = on ? baseAnmHook : nullptr;
    cr::mod::hooks::actorPreExec = on ? preExecHook : nullptr;
    cr::mod::hooks::actorPostExec = on ? postExecHook : nullptr;
    cr::mod::hooks::actorPreDraw = on ? preDrawHook : nullptr;
    cr::mod::hooks::actorPostDraw = on ? postDrawHook : nullptr;
    cr::mod::hooks::modelEntry = on ? modelEntryHook : nullptr;
    cr::mod::hooks::npcMotion = on ? npcMotionHook : nullptr;
    cr::mod::hooks::modelCalc = on ? modelCalcHook : nullptr;
    cr::mod::hooks::bckEntry = on ? bckEntryHook : nullptr;
    if (!on) {
        clearAllSyncState();
    }
}

int classCaptureAnims(lua_State *L) {
    cr::mod::api::ActorClassManager::instance().enableAnimCapture(lua_toboolean(L, 1) != 0);
    return 0;
}

void clearAllSyncState() {
    actorMorfs().clear();
    actorBases().clear();
    actorPoses().clear();
    xformFollows().clear();
    npcFollows().clear();
    pendingInjects().clear();
    hitEvents().clear();
    gTargetProxies.clear();
    gLookProxies.clear();
    restoreSwap();
}

void cleanupStaleActors() {
    if (!cr::mod::gameReady())
        return;
    for (auto it = actorMorfs().begin(); it != actorMorfs().end();) {
        if (!fopAc_IsActor(it->first) || fopAcM_SearchByID(fopAcM_GetID(it->first)) != it->first)
            it = actorMorfs().erase(it);
        else
            ++it;
    }
    for (auto it = actorBases().begin(); it != actorBases().end();) {
        if (!fopAc_IsActor(it->first) || fopAcM_SearchByID(fopAcM_GetID(it->first)) != it->first)
            it = actorBases().erase(it);
        else
            ++it;
    }
    for (auto it = actorPoses().begin(); it != actorPoses().end();) {
        if (!fopAc_IsActor(it->first) || fopAcM_SearchByID(fopAcM_GetID(it->first)) != it->first)
            it = actorPoses().erase(it);
        else
            ++it;
    }
    for (auto it = xformFollows().begin(); it != xformFollows().end();) {
        if (!fopAc_IsActor(it->first) || fopAcM_SearchByID(fopAcM_GetID(it->first)) != it->first)
            it = xformFollows().erase(it);
        else
            ++it;
    }
    for (auto it = npcFollows().begin(); it != npcFollows().end();) {
        if (!fopAc_IsActor(it->first) || fopAcM_SearchByID(fopAcM_GetID(it->first)) != it->first)
            it = npcFollows().erase(it);
        else
            ++it;
    }
}

constexpr int kPrivCount = 16;

dRes_info_c *privInfos() {
    static dRes_info_c infos[kPrivCount];
    return infos;
}

std::unordered_map<std::string, int> &privStates() {
    static std::unordered_map<std::string, int> s;
    return s;
}

int modelPrivateLoad(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.private_load");
    const char *name = luaL_checkstring(L, 1);
    int &state = privStates()[name];
    if (state == 0) {
        state = dRes_control_c::setRes(name, privInfos(), kPrivCount, "/res/Object/", 0, nullptr) ? 1 : -1;
    }
    if (state == 1) {
        const int rt = dRes_control_c::syncRes(name, privInfos(), kPrivCount);
        if (rt == 0)
            state = 2;
        else if (rt < 0)
            state = -1;
    }
    lua_pushboolean(L, state == 2);
    lua_pushinteger(L, state);
    return 2;
}

int modelPrivateModel(lua_State *L) {
    cr::mod::requireGameReady(L, "Model.private_model");
    const char *arc = luaL_checkstring(L, 1);
    J3DModelData *data = nullptr;
    if (lua_type(L, 2) == LUA_TNUMBER)
        data = static_cast<J3DModelData *>(
            dRes_control_c::getRes(arc, static_cast<s32>(lua_tonumber(L, 2)), privInfos(), kPrivCount));
    else
        data = static_cast<J3DModelData *>(dRes_control_c::getRes(arc, luaL_checkstring(L, 2), privInfos(), kPrivCount));
    const u32 flags = static_cast<u32>(luaL_optnumber(L, 3, 0x80000));
    const u32 diff = static_cast<u32>(luaL_optnumber(L, 4, 0));
    pushModel(L, createModelFromData(data, flags, diff));
    return 1;
}

int modelJointCount(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.joint_count");
    lua_pushinteger(L, m ? m->getModelData()->getJointNum() : 0);
    return 1;
}

int modelJointMtx(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.joint_mtx");
    const int joint = luaL_checkinteger(L, 2);
    if (!m || joint < 0 || joint >= m->getModelData()->getJointNum())
        luaL_error(L, "Model.joint_mtx: joint %d is out of range", joint);
    lua_pushlightuserdata(L, m->getAnmMtx(joint));
    return 1;
}

int modelBaseMtx(lua_State *L) {
    J3DModel *m = checkModel(L, 1, "Model.base_mtx");
    lua_pushlightuserdata(L, m ? &m->getBaseTRMtx()[0][0] : nullptr);
    return 1;
}

int modelRecalc(lua_State *L) {
    if (J3DModel *m = checkModel(L, 1, "Model.recalc"))
        m->calcWeightEnvelopeMtx();
    return 0;
}

int modelDraw(lua_State *L) {
    void *actorPtr = cr::mod::lua::checkPointer(L, 1, "Model.draw");
    J3DModel *m = checkModel(L, 2, "Model.draw");
    if (!actorPtr || !m)
        return 0;
    auto *actor = static_cast<fopAc_ac_c *>(actorPtr);
    const int tevMode = luaL_optinteger(L, 3, 10);
    g_env_light.settingTevStruct(tevMode, &actor->current.pos, &actor->tevStr);
    if (lua_gettop(L) >= 9) {
        actor->tevStr.TevColor.r = static_cast<s16>(lua_tointeger(L, 4));
        actor->tevStr.TevColor.g = static_cast<s16>(lua_tointeger(L, 5));
        actor->tevStr.TevColor.b = static_cast<s16>(lua_tointeger(L, 6));
        actor->tevStr.TevKColor.r = static_cast<u8>(lua_tointeger(L, 7));
        actor->tevStr.TevKColor.g = static_cast<u8>(lua_tointeger(L, 8));
        actor->tevStr.TevKColor.b = static_cast<u8>(lua_tointeger(L, 9));
    }
    g_env_light.setLightTevColorType_MAJI(m, &actor->tevStr);
    mDoExt_modelEntryDL(m);
    return 0;
}

int modelSetActorModel(lua_State *L) {
    void *actorPtr = cr::mod::lua::checkPointer(L, 1, "Model.attach_to_actor");
    J3DModel *m = checkModel(L, 2, "Model.attach_to_actor");
    if (actorPtr)
        static_cast<fopAc_ac_c *>(actorPtr)->model = m;
    return 0;
}

}

actor_process_profile_definition g_profile_LUA_ACTOR = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 7,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_LUA_ACTOR_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daLuaActor_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_DMIDNA_e,
    /* Actor SubMtd */ &l_daLuaActor_Method,
    /* Status       */ fopAcStts_NOPAUSE_e,
    /* Group        */ fopAc_ENV_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

namespace cr::mod::api {

int openCourageApiActorClass(lua_State *L) {
    lua_createtable(L, 0, 12);
    lua::setFunction(L, "define", classDefine);
    lua::setFunction(L, "spawn", classSpawn);
    lua::setFunction(L, "find", classFind);
    lua::setFunction(L, "delete", classDelete);
    lua::setFunction(L, "find_any", classFindAny);
    lua::setFunction(L, "find_any_name", classFindName);
    lua::setFunction(L, "id_of", classIdOf);
    lua::setFunction(L, "state", classState);
    lua::setFunction(L, "hit", classHit);
    lua::setFunction(L, "anim_state", classAnimState);
    lua::setFunction(L, "aux_anim_states", classAuxAnimStates);
    lua::setFunction(L, "pose_state", classPoseState);
    lua::setFunction(L, "transform_drive", classTransformDrive);
    lua::setFunction(L, "npc_motion_state", classNpcMotionState);
    lua::setFunction(L, "npc_motion_drive", classNpcMotionDrive);
    lua::setFunction(L, "pose_drive", classPoseDrive);
    lua::setFunction(L, "aux_anim_drive", classAuxAnimDrive);
    lua::setFunction(L, "event_partners", classEventPartners);
    lua::setFunction(L, "anim_drive", classAnimDrive);
    lua::setFunction(L, "capture_anims", classCaptureAnims);
    lua::setFunction(L, "scan_actors", classScanActors);
    lua::setFunction(L, "drain_hits", classDrainHits);
    lua::setFunction(L, "inject_hit", classInjectHit);
    lua::setFunction(L, "stage_flags_get", classStageFlagsGet);
    lua::setFunction(L, "stage_flags_set", classStageFlagsSet);
    lua::setFunction(L, "set_enemy_targets", classSetEnemyTargets);
    lua::setFunction(L, "hook_stats", classHookStats);
    lua::setFunction(L, "set_npc_look_targets", classSetNpcLookTargets);
    lua::setFunction(L, "remove_actor", classRemoveActor);
    lua::setFunction(L, "capture_hits", classCaptureHits);
    lua::setFunction(L, "link_blocking", classLinkBlocking);
    lua::setFunction(L, "link_react", classLinkReact);
    lua::setFunction(L, "carried", classCarried);
    lua::setFunction(L, "shadow", classShadow);
    lua::setFunction(L, "shadow_add", classShadowAdd);
    lua::setFunction(L, "move", classMove);
    lua_setreadonly(L, -1, true);
    return 1;
}

int openCourageApiModel(lua_State *L) {
    lua_createtable(L, 0, 30);
    lua::setFunction(L, "create", modelCreate);
    lua::setFunction(L, "from_res", modelFromRes);
    lua::setFunction(L, "load_alanm", modelLoadAlanm);
    lua::setFunction(L, "fx_capture", modelFxCapture);
    lua::setFunction(L, "fx_drain", modelFxDrain);
    lua::setFunction(L, "fx_emit", modelFxEmit);
    lua::setFunction(L, "link_tev", modelLinkTev);
    lua::setFunction(L, "link_warp", modelLinkWarp);
    lua::setFunction(L, "warp_set", modelWarpSet);
    lua::setFunction(L, "private_load", modelPrivateLoad);
    lua::setFunction(L, "private_model", modelPrivateModel);
    lua::setFunction(L, "data", modelData);
    lua::setFunction(L, "of_actor", modelOf);
    lua::setFunction(L, "res_of", modelResOf);
    lua::setFunction(L, "arc_request", modelArcRequest);
    lua::setFunction(L, "arc_release", modelArcRelease);
    lua::setFunction(L, "link_props", modelLinkProps);
    lua::setFunction(L, "world_props", modelWorldProps);
    lua::setFunction(L, "link_flags", modelLinkFlags);
    lua::setFunction(L, "shape_mask", modelShapeMask);
    lua::setFunction(L, "set_shape_mask", modelSetShapeMask);
    lua::setFunction(L, "joint_count", modelJointCount);
    lua::setFunction(L, "joint_mtx", modelJointMtx);
    lua::setFunction(L, "base_mtx", modelBaseMtx);
    lua::setFunction(L, "recalc", modelRecalc);
    lua::setFunction(L, "draw", modelDraw);
    lua::setFunction(L, "attach_to_actor", modelSetActorModel);
    lua_setreadonly(L, -1, true);
    return 1;
}

}
