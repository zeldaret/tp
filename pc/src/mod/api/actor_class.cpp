#include "cr/mod/api/actor_class.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/game_api.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/module.hpp"
#include "cr/mod/runtime.hpp"

#include "SSystem/SComponent/c_sxyz.h"
#include "SSystem/SComponent/c_xyz.h"
#include "d/actor/d_a_alink.h"
#include "d/d_bg_s_gnd_chk.h"
#include "d/d_cc_d.h"
#include "d/d_resorce.h"
#include "res/Object/Always.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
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
#include <unordered_map>
#include <vector>

namespace {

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

static dCcD_SrcCyl l_luaCylSrc = {
    {
        {0x0, {{0x0, 0x0, 0x0}, {0xd8fbfdff, 0x43}, 0x79}},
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
            if (def->hasCarry || def->hasTarget) {
                attention_info.position.x = current.pos.x;
                const f32 offY = def->hasTarget ? def->targetOffY : def->carryOffY;
                attention_info.position.y = current.pos.y + offY;
                attention_info.position.z = current.pos.z;
                eyePos = attention_info.position;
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

int classFind(lua_State *L) {
    const auto id = static_cast<fpc_ProcID>(luaL_checknumber(L, 1));
    fopAc_ac_c *actor = cr::mod::gameReady() ? fopAcM_SearchByID(id) : nullptr;
    if (actor == nullptr || fopAcM_GetName(actor) != fpcNm_LUA_ACTOR_e)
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

int classIdOf(lua_State *L) {
    void *p = cr::mod::lua::checkPointer(L, 1, "ActorClass.id_of");
    if (!p || !cr::mod::gameReady() || !fopAc_IsActor(p)) {
        lua_pushnil(L);
        return 1;
    }
    auto *actor = static_cast<fopAc_ac_c *>(p);
    const fpc_ProcID id = fopAcM_GetID(actor);
    if (fopAcM_SearchByID(id) != actor)
        lua_pushnil(L);
    else
        lua_pushnumber(L, static_cast<double>(id));
    return 1;
}

int classDelete(lua_State *L) {
    const auto id = static_cast<fpc_ProcID>(luaL_checknumber(L, 1));
    fopAc_ac_c *actor = cr::mod::gameReady() ? fopAcM_SearchByID(id) : nullptr;
    if (actor != nullptr && fopAcM_GetName(actor) == fpcNm_LUA_ACTOR_e)
        fopAcM_delete(actor);
    return 0;
}

daLuaActor_c *checkLuaActor(lua_State *L, int index, const char *what) {
    void *p = cr::mod::lua::checkPointer(L, index, what);
    if (!p || !fopAc_IsActor(p) || fopAcM_GetName(static_cast<fopAc_ac_c *>(p)) != fpcNm_LUA_ACTOR_e)
        luaL_error(L, "%s: not a Lua actor", what);
    return static_cast<daLuaActor_c *>(p);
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
    lua_pushboolean(L, fopAcM_checkCarryNow(actor) != 0);
    return 1;
}

int classHit(lua_State *L) {
    daLuaActor_c *actor = checkLuaActor(L, 1, "ActorClass.hit");
    if (!actor->mHasCyl || !actor->mCyl.ChkTgHit()) {
        lua_pushnil(L);
        return 1;
    }
    fopAc_ac_c *hitter = actor->mCyl.GetTgHitAc();
    if (hitter)
        lua_pushlightuserdata(L, hitter);
    else
        lua_pushboolean(L, 1);
    cCcD_Obj *obj = actor->mCyl.GetTgHitObj();
    lua_pushinteger(L, obj ? obj->GetAtAtp() : 1);
    bool big = false;
    if (hitter && fopAcM_GetName(hitter) == fpcNm_ALINK_e) {
        switch (static_cast<daAlink_c *>(hitter)->mProcID) {
        case daAlink_c::PROC_CUT_FINISH_JUMP_UP:
        case daAlink_c::PROC_CUT_JUMP:
        case daAlink_c::PROC_CUT_TURN:
        case daAlink_c::PROC_CUT_TURN_MOVE:
        case daAlink_c::PROC_CUT_DOWN:
        case daAlink_c::PROC_CUT_HEAD:
        case daAlink_c::PROC_CUT_LARGE_JUMP:
            big = true;
            break;
        default:
            break;
        }
    }
    lua_pushboolean(L, big);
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

class ActorClassModule : public cr::mod::IModModule {
public:
    static ActorClassModule &instance() {
        static ActorClassModule s;
        return s;
    }

    void onModUnload(std::string_view modId) override {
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

    void onShutdown() override {}

    void onUpdate() override {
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
};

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

extern void (*g_crParticleHook)(u16, const cXyz *, const csXyz *, const cXyz *, u8);
extern void (*g_crParticleKeyHook)(u32, u16, const cXyz *, const csXyz *, const cXyz *, u8);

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
    g_crParticleHook = lua_toboolean(L, 1) ? fxCapture : nullptr;
    g_crParticleKeyHook = lua_toboolean(L, 1) ? fxCaptureKeyed : nullptr;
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

namespace cr::mod {

int openCourageApiActorClass(lua_State *L) {
    static bool registered = false;
    if (!registered) {
        ModuleRegistry::instance().registerModule(&ActorClassModule::instance());
        registered = true;
    }
    lua_createtable(L, 0, 12);
    lua::setFunction(L, "define", classDefine);
    lua::setFunction(L, "spawn", classSpawn);
    lua::setFunction(L, "find", classFind);
    lua::setFunction(L, "delete", classDelete);
    lua::setFunction(L, "find_any", classFindAny);
    lua::setFunction(L, "id_of", classIdOf);
    lua::setFunction(L, "state", classState);
    lua::setFunction(L, "hit", classHit);
    lua::setFunction(L, "link_blocking", classLinkBlocking);
    lua::setFunction(L, "link_react", classLinkReact);
    lua::setFunction(L, "carried", classCarried);
    lua::setFunction(L, "shadow", classShadow);
    lua::setFunction(L, "shadow_add", classShadowAdd);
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
