#include "cr/mod/api/anim.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "SSystem/SComponent/c_phase.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/J3DGraphAnimator/J3DModelData.h"
#include "JSystem/JUtility/JUTNameTab.h"
#include "JSystem/J3DGraphAnimator/J3DJoint.h"
#include "JSystem/J3DGraphBase/J3DSys.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" {
extern void (*g_crAnimActorPreDrawHook)(fopAc_ac_c*);
}

namespace cr::mod::api {
namespace {

struct AnimLayer {
    int id = 0;
    fpc_ProcID parentId = fpcM_ERROR_PROCESS_ID_e;
    fopAc_ac_c* parent = nullptr;
    std::string arcName;
    std::string modId;
    int resIdx = 0;
    bool loop = true;
    f32 rate = 1.0f;
    f32 startFrame = 0.0f;
    std::vector<int> joints;
    request_of_phase_process_class phase{};
    mDoExt_bckAnm anm{};
    bool ready = false;
    bool failed = false;
    bool loadIssued = false;

    ~AnimLayer() {
        if (ready && parent != nullptr && parent->model != nullptr) {
            J3DModelData* data = parent->model->getModelData();
            if (data != nullptr) {
                if (joints.empty()) {
                    anm.remove(data);
                } else {
                    for (int j : joints) {
                        if (j >= 0 && j < static_cast<int>(data->getJointNum())) {
                            anm.removeJoint(data, static_cast<u16>(j));
                        }
                    }
                }
            }
        }
        if (loadIssued) {
            dComIfG_resDelete(&phase, arcName.c_str());
        }
    }
};

struct JointOverrides {
    fopAc_ac_c* parent = nullptr;
    fpc_ProcID parentId = fpcM_ERROR_PROCESS_ID_e;
    std::string modId;
    std::vector<JointTransform> joints;
};

std::vector<std::unique_ptr<AnimLayer>> s_layers;
std::unordered_map<int, AnimLayer*> s_layersById;
std::vector<std::unique_ptr<JointOverrides>> s_jointOverrides;
std::unordered_map<fpc_ProcID, std::vector<AnimLayer*>> s_actorLayers;
std::unordered_map<fpc_ProcID, JointOverrides*> s_actorOverrides;
int s_nextId = 1;

void rebuildActorMaps() {
    s_layersById.clear();
    s_actorLayers.clear();
    for (const auto& a : s_layers) {
        s_layersById[a->id] = a.get();
        s_actorLayers[a->parentId].push_back(a.get());
    }
    s_actorOverrides.clear();
    for (const auto& o : s_jointOverrides) {
        s_actorOverrides[o->parentId] = o.get();
    }
}

JointOverrides* s_activeOverrides = nullptr;
J3DModel* s_activeModel = nullptr;

JointOverrides* findOverrides(void* actorPtr) {
    if (!actorPtr) return nullptr;
    const fpc_ProcID id = fopAcM_GetID(static_cast<fopAc_ac_c*>(actorPtr));
    auto it = s_actorOverrides.find(id);
    if (it != s_actorOverrides.end() && it->second->parent == static_cast<fopAc_ac_c*>(actorPtr)) {
        return it->second;
    }
    return nullptr;
}

int jointOverrideCallBack(J3DJoint* joint, int phase) {
    if (phase != 0 || s_activeOverrides == nullptr || s_activeModel == nullptr) return 1;
    u16 no = joint->getJntNo();
    for (const JointTransform& xf : s_activeOverrides->joints) {
        if (xf.joint != static_cast<int>(no)) continue;
        mDoMtx_stack_c::copy(J3DSys::mCurrentMtx);
        if (xf.hasRot) {
            mDoMtx_stack_c::XYZrotM(xf.rotX, xf.rotY, xf.rotZ);
        }
        cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
        if (xf.hasScale) {
            mDoMtx_stack_c::scaleM(xf.scaleX, xf.scaleY, xf.scaleZ);
        }
        s_activeModel->setAnmMtx(no, mDoMtx_stack_c::get());
        break;
    }
    return 1;
}

AnimLayer* findById(int id) {
    auto it = s_layersById.find(id);
    if (it != s_layersById.end()) return it->second;
    return nullptr;
}

void stepLoad(AnimLayer* a) {
    a->loadIssued = true;
    int phase = dComIfG_resLoad(&a->phase, a->arcName.c_str());
    if (phase == cPhs_COMPLEATE_e) {
        auto* bck = static_cast<J3DAnmTransform*>(dComIfG_getObjectRes(a->arcName.c_str(), a->resIdx));
        if (bck == nullptr) {
            a->failed = true;
            return;
        }
        a->anm.init(bck, 1, a->loop ? J3DFrameCtrl::EMode_LOOP : J3DFrameCtrl::EMode_NONE, a->rate,
                    static_cast<s16>(a->startFrame), -1, false);
        a->anm.setFrame(a->startFrame);
        a->ready = true;
    } else if (phase == cPhs_ERROR_e) {
        a->failed = true;
    }
}

void onActorPreDrawCallback(fopAc_ac_c* actor) {
    AnimationManager::instance().onActorPreDraw(actor);
}

} // namespace

AnimationManager &AnimationManager::instance() {
    static AnimationManager s_instance;
    return s_instance;
}

void AnimationManager::install() {
    g_crAnimActorPreDrawHook = onActorPreDrawCallback;
}

void AnimationManager::update() {
    bool layersRemoved = false;
    for (size_t i = 0; i < s_layers.size();) {
        AnimLayer* a = s_layers[i].get();
        if (fopAcM_SearchByID(a->parentId) != a->parent) {
            s_layers.erase(s_layers.begin() + i);
            layersRemoved = true;
            continue;
        }
        if (!a->ready && !a->failed) {
            stepLoad(a);
        }
        ++i;
    }

    const size_t overridesBefore = s_jointOverrides.size();
    std::erase_if(s_jointOverrides, [](const std::unique_ptr<JointOverrides>& o) {
        return fopAcM_SearchByID(o->parentId) != o->parent;
    });

    if (layersRemoved || s_jointOverrides.size() != overridesBefore) {
        rebuildActorMaps();
    }
}

void AnimationManager::shutdown() {
    s_layers.clear();
    s_layersById.clear();
    s_jointOverrides.clear();
    s_actorLayers.clear();
    s_actorOverrides.clear();
}

int AnimationManager::play(void *actorPtr, const char *arcName, int resIdx, const AnimParams *params) {
    if (!actorPtr || !arcName || !arcName[0] || resIdx < 0) return -1;
    if (!fopAc_IsActor(actorPtr)) return -1;
    auto* actor = static_cast<fopAc_ac_c*>(actorPtr);

    auto a = std::make_unique<AnimLayer>();
    a->id = s_nextId++;
    a->parent = actor;
    a->parentId = fopAcM_GetID(actor);
    a->arcName = arcName;
    a->resIdx = resIdx;
    a->loop = params ? params->loop : true;
    a->rate = params ? params->rate : 1.0f;
    a->startFrame = params ? params->startFrame : 0.0f;
    if (params && params->joints && params->numJoints > 0) {
        a->joints.assign(params->joints, params->joints + params->numJoints);
    }
    a->modId = std::string(activeModId());
    int id = a->id;
    s_layers.push_back(std::move(a));
    rebuildActorMaps();
    return id;
}

bool AnimationManager::isReady(int id) const {
    AnimLayer* a = findById(id);
    return a != nullptr && a->ready;
}

bool AnimationManager::isDone(int id) const {
    AnimLayer* a = findById(id);
    if (a == nullptr) return true;
    if (!a->ready) return false;
    return a->anm.isStop() != 0;
}

f32 AnimationManager::getFrame(int id) const {
    AnimLayer* a = findById(id);
    return (a && a->ready) ? a->anm.getFrame() : 0.0f;
}

bool AnimationManager::setFrame(int id, f32 frame) {
    AnimLayer* a = findById(id);
    if (!a || !a->ready) return false;
    a->anm.setFrame(frame);
    return true;
}

bool AnimationManager::setRate(int id, f32 rate) {
    AnimLayer* a = findById(id);
    if (!a) return false;
    a->rate = rate;
    if (a->ready) a->anm.setPlaySpeed(rate);
    return true;
}

void AnimationManager::stop(int id) {
    for (size_t i = 0; i < s_layers.size(); ++i) {
        if (s_layers[i]->id == id) {
            s_layers.erase(s_layers.begin() + i);
            rebuildActorMaps();
            return;
        }
    }
}

void AnimationManager::stopAll(void *actorPtr) {
    const size_t before = s_layers.size();
    std::erase_if(s_layers, [actorPtr](const std::unique_ptr<AnimLayer>& a) {
        return a->parent == static_cast<fopAc_ac_c*>(actorPtr);
    });
    if (s_layers.size() != before) {
        rebuildActorMaps();
    }
}

bool AnimationManager::setJointTransform(void *actorPtr, const JointTransform &xf) {
    if (!actorPtr || !fopAc_IsActor(actorPtr)) return false;
    JointOverrides* o = findOverrides(actorPtr);
    if (o == nullptr) {
        auto created = std::make_unique<JointOverrides>();
        created->parent = static_cast<fopAc_ac_c*>(actorPtr);
        created->parentId = fopAcM_GetID(created->parent);
        created->modId = std::string(activeModId());
        o = created.get();
        s_jointOverrides.push_back(std::move(created));
        rebuildActorMaps();
    }
    for (JointTransform& existing : o->joints) {
        if (existing.joint == xf.joint) {
            existing = xf;
            return true;
        }
    }
    o->joints.push_back(xf);
    return true;
}

void AnimationManager::clearJointTransforms(void *actorPtr) {
    const size_t before = s_jointOverrides.size();
    std::erase_if(s_jointOverrides, [actorPtr](const std::unique_ptr<JointOverrides>& o) {
        return o->parent == static_cast<fopAc_ac_c*>(actorPtr);
    });
    if (s_jointOverrides.size() != before) {
        rebuildActorMaps();
    }
}

void AnimationManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    const size_t layersBefore = s_layers.size();
    std::erase_if(s_layers, [modId](const std::unique_ptr<AnimLayer>& a) {
        return a->modId == modId;
    });
    const size_t overridesBefore = s_jointOverrides.size();
    std::erase_if(s_jointOverrides, [modId](const std::unique_ptr<JointOverrides>& o) {
        return o->modId == modId;
    });
    if (s_layers.size() != layersBefore || s_jointOverrides.size() != overridesBefore) {
        rebuildActorMaps();
    }
}

void AnimationManager::onActorPreDraw(fopAc_ac_c *actor) {
    if (!actor || (s_actorLayers.empty() && s_actorOverrides.empty())) return;
    const fpc_ProcID actorId = fopAcM_GetID(actor);

    auto layerIt = s_actorLayers.find(actorId);
    auto overrideIt = s_actorOverrides.find(actorId);
    if (layerIt == s_actorLayers.end() && overrideIt == s_actorOverrides.end()) return;

    J3DModel* model = actor->model;
    if (model == nullptr) return;
    J3DModelData* data = model->getModelData();
    if (data == nullptr) return;

    bool applied = false;
    if (layerIt != s_actorLayers.end()) {
        for (AnimLayer* a : layerIt->second) {
            if (a->parent != actor || !a->ready) continue;
            if (a->joints.empty()) {
                a->anm.entry(data, a->anm.getFrame());
            } else {
                for (int j : a->joints) {
                    if (j >= 0 && j < static_cast<int>(data->getJointNum())) {
                        a->anm.entryJoint(data, static_cast<u16>(j), a->anm.getFrame());
                    }
                }
            }
            a->anm.play();
            applied = true;
        }
    }

    JointOverrides* overrides = (overrideIt != s_actorOverrides.end()) ? overrideIt->second : nullptr;
    if (overrides != nullptr && (overrides->parent != actor || overrides->joints.empty())) {
        overrides = nullptr;
    }

    if (!applied && overrides == nullptr) return;

    if (overrides != nullptr) {
        std::vector<J3DJointCallBack> saved;
        saved.reserve(overrides->joints.size());
        for (const JointTransform& xf : overrides->joints) {
            J3DJoint* joint = (xf.joint >= 0 && xf.joint < static_cast<int>(data->getJointNum()))
                ? data->getJointNodePointer(static_cast<u16>(xf.joint)) : nullptr;
            saved.push_back(joint ? joint->getCallBack() : nullptr);
            if (joint) joint->setCallBack(jointOverrideCallBack);
        }
        s_activeOverrides = overrides;
        s_activeModel = model;
        model->calc();
        s_activeOverrides = nullptr;
        s_activeModel = nullptr;
        for (size_t i = 0; i < overrides->joints.size(); ++i) {
            int idx = overrides->joints[i].joint;
            if (idx >= 0 && idx < static_cast<int>(data->getJointNum())) {
                data->getJointNodePointer(static_cast<u16>(idx))->setCallBack(saved[i]);
            }
        }
        return;
    }

    model->calc();
}

int openCourageAnim(lua_State *L) {
    sol::state_view lua(L);
    sol::table anim = lua.create_table();

    anim["play"] = [](sol::this_state s, void* actor, const char* arc, int resIdx, sol::optional<sol::table> opt) -> sol::object {
        if (!actor) return sol::make_object(s, sol::lua_nil);
        AnimParams p{};
        std::vector<int> joints;
        if (opt) {
            p.loop = opt->get_or("loop", true);
            p.rate = opt->get_or("rate", 1.0f);
            p.startFrame = opt->get_or("start", 0.0f);
            sol::optional<sol::table> js = (*opt)["joints"];
            if (js) {
                for (auto& kv : *js) {
                    if (kv.second.is<int>()) joints.push_back(kv.second.as<int>());
                }
            }
        }
        if (!joints.empty()) {
            p.joints = joints.data();
            p.numJoints = static_cast<int>(joints.size());
        }
        int id = AnimationManager::instance().play(actor, arc, resIdx, &p);
        if (id < 0) return sol::make_object(s, sol::lua_nil);
        return sol::make_object(s, id);
    };

    anim["stop"] = [](int id) {
        AnimationManager::instance().stop(id);
    };

    anim["stop_all"] = [](void* actor) {
        if (actor) AnimationManager::instance().stopAll(actor);
    };

    anim["is_ready"] = [](int id) -> bool {
        return AnimationManager::instance().isReady(id);
    };

    anim["is_done"] = [](int id) -> bool {
        return AnimationManager::instance().isDone(id);
    };

    anim["frame"] = [](int id) -> double {
        return static_cast<double>(AnimationManager::instance().getFrame(id));
    };

    anim["set_frame"] = [](int id, float frame) -> bool {
        return AnimationManager::instance().setFrame(id, frame);
    };

    anim["set_rate"] = [](int id, float rate) -> bool {
        return AnimationManager::instance().setRate(id, rate);
    };

    anim["set_joint_transform"] = [](void* actor, int jointIdx, sol::optional<sol::table> opt) -> bool {
        if (!actor) return false;
        JointTransform xf{};
        xf.joint = jointIdx;
        if (opt) {
            sol::optional<sol::table> scale = (*opt)["scale"];
            if (scale) {
                xf.hasScale = true;
                xf.scaleX = (*scale)[1].get_or(1.0f);
                xf.scaleY = (*scale)[2].get_or(1.0f);
                xf.scaleZ = (*scale)[3].get_or(1.0f);
            }
            sol::optional<sol::table> rot = (*opt)["rot"];
            if (rot) {
                xf.hasRot = true;
                xf.rotX = static_cast<s16>((*rot)[1].get_or(0.0f) * 182.044f);
                xf.rotY = static_cast<s16>((*rot)[2].get_or(0.0f) * 182.044f);
                xf.rotZ = static_cast<s16>((*rot)[3].get_or(0.0f) * 182.044f);
            }
        }
        return AnimationManager::instance().setJointTransform(actor, xf);
    };

    anim["clear_joint_transforms"] = [](void* actor) {
        if (actor) AnimationManager::instance().clearJointTransforms(actor);
    };

    sol::stack::push(L, anim);
    return 1;
}

} // namespace cr::mod::api

