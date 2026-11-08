#include "cr/mod/api/attach.hpp"

#include "cr/mod/api/component.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"

#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "SSystem/SComponent/c_phase.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/J3DGraphAnimator/J3DModelData.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

extern "C" {
extern void (*g_crAttachActorDrawHook)(fopAc_ac_c*);
}

namespace cr::mod::api {
namespace {

struct Attachment {
    int id = 0;
    fpc_ProcID parentId = fpcM_ERROR_PROCESS_ID_e;
    fopAc_ac_c* parent = nullptr;
    std::string arcName;
    std::string modId;
    int resIdx = 0;
    int baseJoint = -1;
    std::vector<JointPair> pairs;
    std::vector<std::pair<int, bool>> shapeVis;
    request_of_phase_process_class phase{};
    dKy_tevstr_c tevStr{};
    J3DModel* model = nullptr;
    bool failed = false;
    f32 offX = 0.0f;
    f32 offY = 0.0f;
    f32 offZ = 0.0f;
    s16 rotX = 0;
    s16 rotY = 0;
    s16 rotZ = 0;
    bool hasOffset = false;

    ~Attachment() {
        if (model) {
            delete model;
            model = nullptr;
        }
        dComIfG_resDelete(&phase, arcName.c_str());
    }
};

std::vector<std::unique_ptr<Attachment>> s_attachments;
std::unordered_map<int, Attachment*> s_attachmentsById;
std::unordered_map<fpc_ProcID, std::vector<Attachment*>> s_actorAttachments;
int s_nextId = 1;

void rebuildActorMap() {
    s_actorAttachments.clear();
    s_attachmentsById.clear();
    for (const auto& a : s_attachments) {
        s_attachmentsById[a->id] = a.get();
        s_actorAttachments[a->parentId].push_back(a.get());
    }
}

void applyShapeVis(Attachment* a) {
    if (!a || !a->model) return;
    J3DModelData* data = a->model->getModelData();
    if (!data) return;
    for (const auto& sv : a->shapeVis) {
        if (sv.first < 0 || sv.first >= static_cast<int>(data->getMaterialNum())) continue;
        J3DMaterial* mat = data->getMaterialNodePointer(static_cast<u16>(sv.first));
        if (!mat || !mat->getShape()) continue;
        if (sv.second) {
            mat->getShape()->show();
        } else {
            mat->getShape()->hide();
        }
    }
}

void stepLoad(Attachment* a) {
    int phase = dComIfG_resLoad(&a->phase, a->arcName.c_str());
    if (phase == cPhs_COMPLEATE_e) {
        auto* data = static_cast<J3DModelData*>(dComIfG_getObjectRes(a->arcName.c_str(), a->resIdx));
        J3DModel* model = data ? mDoExt_J3DModel__create(data, 0, 0x11000084) : nullptr;
        if (!model) {
            a->failed = true;
            return;
        }
        dKy_tevstr_init(&a->tevStr, static_cast<s8>(fopAcM_GetRoomNo(a->parent)), 0xFF);
        a->model = model;
        applyShapeVis(a);
    } else if (phase == cPhs_ERROR_e) {
        a->failed = true;
    }
}

Attachment* findById(int id) {
    auto it = s_attachmentsById.find(id);
    if (it != s_attachmentsById.end()) return it->second;
    return nullptr;
}

void onActorDrawCallback(fopAc_ac_c* actor) {
    AttachmentManager::instance().onActorDraw(actor);
    ComponentManager::instance().onActorDraw(actor);
}

} // namespace

AttachmentManager &AttachmentManager::instance() {
    static AttachmentManager s_instance;
    return s_instance;
}

void AttachmentManager::install() {
    g_crAttachActorDrawHook = onActorDrawCallback;
}

void AttachmentManager::update() {
    bool removed = false;
    for (size_t i = 0; i < s_attachments.size();) {
        Attachment* a = s_attachments[i].get();
        if (fopAcM_SearchByID(a->parentId) != a->parent) {
            s_attachments.erase(s_attachments.begin() + i);
            removed = true;
            continue;
        }
        if (!a->model && !a->failed) {
            stepLoad(a);
        }
        ++i;
    }
    if (removed) {
        rebuildActorMap();
    }
}

void AttachmentManager::shutdown() {
    s_attachments.clear();
    s_attachmentsById.clear();
    s_actorAttachments.clear();
}

int AttachmentManager::attach(void *actorPtr, const char *arcName, int resIdx, int baseJoint,
                              const JointPair *pairs, int numPairs) {
    if (!actorPtr || !arcName || !arcName[0] || resIdx < 0) return -1;
    if (!fopAc_IsActor(actorPtr)) return -1;
    auto* actor = static_cast<fopAc_ac_c*>(actorPtr);

    auto att = std::make_unique<Attachment>();
    att->id = s_nextId++;
    att->parent = actor;
    att->parentId = fopAcM_GetID(actor);
    att->arcName = arcName;
    att->resIdx = resIdx;
    att->baseJoint = baseJoint;
    if (pairs && numPairs > 0) {
        att->pairs.assign(pairs, pairs + numPairs);
    }
    att->modId = std::string(activeModId());
    int id = att->id;
    s_attachments.push_back(std::move(att));
    rebuildActorMap();
    return id;
}

bool AttachmentManager::isReady(int id) const {
    Attachment* a = findById(id);
    return a != nullptr && a->model != nullptr;
}

bool AttachmentManager::setOffset(int id, f32 tx, f32 ty, f32 tz, s16 rx, s16 ry, s16 rz) {
    Attachment* a = findById(id);
    if (!a) return false;
    a->offX = tx;
    a->offY = ty;
    a->offZ = tz;
    a->rotX = rx;
    a->rotY = ry;
    a->rotZ = rz;
    a->hasOffset = tx != 0.0f || ty != 0.0f || tz != 0.0f || rx || ry || rz;
    return true;
}

bool AttachmentManager::setShapeVis(int id, int matIdx, bool visible) {
    Attachment* a = findById(id);
    if (!a) return false;
    a->shapeVis.emplace_back(matIdx, visible);
    if (a->model) applyShapeVis(a);
    return true;
}

void AttachmentManager::detach(int id) {
    for (size_t i = 0; i < s_attachments.size(); ++i) {
        if (s_attachments[i]->id == id) {
            s_attachments.erase(s_attachments.begin() + i);
            rebuildActorMap();
            return;
        }
    }
}

void AttachmentManager::detachAll(void *actorPtr) {
    const size_t before = s_attachments.size();
    std::erase_if(s_attachments, [actorPtr](const std::unique_ptr<Attachment>& a) {
        return a->parent == static_cast<fopAc_ac_c*>(actorPtr);
    });
    if (s_attachments.size() != before) {
        rebuildActorMap();
    }
}

void AttachmentManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    const size_t before = s_attachments.size();
    std::erase_if(s_attachments, [modId](const std::unique_ptr<Attachment>& a) {
        return a->modId == modId;
    });
    if (s_attachments.size() != before) {
        rebuildActorMap();
    }
}

void AttachmentManager::onActorDraw(fopAc_ac_c *actor) {
    if (!actor || s_actorAttachments.empty()) return;
    if (dComIfGp_getLinkPlayer() == nullptr) return;
    const fpc_ProcID actorId = fopAcM_GetID(actor);

    auto it = s_actorAttachments.find(actorId);
    if (it == s_actorAttachments.end()) return;

    for (Attachment* a : it->second) {
        if (a->parent != actor || !a->model) continue;
        J3DModel* body = actor->model;
        if (!body) continue;

        J3DModelData* bodyData = body->getModelData();
        int bodyJoints = bodyData ? static_cast<int>(bodyData->getJointNum()) : 0;
        if (a->baseJoint >= 0 && a->baseJoint < bodyJoints) {
            if (a->hasOffset) {
                mDoMtx_stack_c::copy(body->getAnmMtx(a->baseJoint));
                mDoMtx_stack_c::transM(a->offX, a->offY, a->offZ);
                if (a->rotX || a->rotY || a->rotZ) {
                    mDoMtx_stack_c::XYZrotM(a->rotX, a->rotY, a->rotZ);
                }
                a->model->setBaseTRMtx(mDoMtx_stack_c::get());
            } else {
                a->model->setBaseTRMtx(body->getAnmMtx(a->baseJoint));
            }
        } else {
            a->model->setBaseTRMtx(body->getBaseTRMtx());
        }

        a->model->calc();
        J3DModelData* attData = a->model->getModelData();
        int attJoints = attData ? static_cast<int>(attData->getJointNum()) : 0;
        for (const JointPair& p : a->pairs) {
            if (p.dst < 0 || p.dst >= attJoints) continue;
            if (p.src < 0 || p.src >= bodyJoints) continue;
            a->model->setAnmMtx(p.dst, body->getAnmMtx(p.src));
        }

        g_env_light.settingTevStruct(0, &actor->current.pos, &a->tevStr);
        g_env_light.setLightTevColorType_MAJI(a->model, &a->tevStr);
        mDoExt_modelEntryDL(a->model);
    }
}

int openCourageAttach(lua_State *L) {
    sol::state_view lua(L);
    sol::table attach = lua.create_table();

    attach["attach"] = [](sol::this_state s, void* actor, const char* arc, int resIdx, sol::optional<sol::table> opt) -> sol::object {
        if (!actor) return sol::make_object(s, sol::lua_nil);
        int baseJoint = -1;
        std::vector<JointPair> pairs;
        std::vector<int> hideMats;
        std::vector<int> showMats;
        f32 offX = 0.0f, offY = 0.0f, offZ = 0.0f;
        f32 rotX = 0.0f, rotY = 0.0f, rotZ = 0.0f;
        bool hasOffset = false;

        if (opt) {
            baseJoint = opt->get_or("base", -1);
            sol::optional<sol::table> joints = (*opt)["joints"];
            if (joints) {
                for (auto& kv : *joints) {
                    if (!kv.second.is<sol::table>()) continue;
                    sol::table pt = kv.second.as<sol::table>();
                    JointPair p{};
                    p.dst = pt[1].get_or(-1);
                    p.src = pt[2].get_or(-1);
                    pairs.push_back(p);
                }
            }
            sol::optional<sol::table> hide = (*opt)["hide_mats"];
            if (hide) {
                for (auto& kv : *hide) {
                    if (kv.second.is<int>()) hideMats.push_back(kv.second.as<int>());
                }
            }
            sol::optional<sol::table> show = (*opt)["show_mats"];
            if (show) {
                for (auto& kv : *show) {
                    if (kv.second.is<int>()) showMats.push_back(kv.second.as<int>());
                }
            }
            sol::optional<sol::table> off = (*opt)["offset"];
            if (off) {
                offX = (*off)[1].get_or(0.0f);
                offY = (*off)[2].get_or(0.0f);
                offZ = (*off)[3].get_or(0.0f);
                hasOffset = true;
            }
            sol::optional<sol::table> rot = (*opt)["rot"];
            if (rot) {
                rotX = (*rot)[1].get_or(0.0f);
                rotY = (*rot)[2].get_or(0.0f);
                rotZ = (*rot)[3].get_or(0.0f);
                hasOffset = true;
            }
        }

        int id = AttachmentManager::instance().attach(
            actor, arc, resIdx, baseJoint,
            pairs.empty() ? nullptr : pairs.data(),
            static_cast<int>(pairs.size())
        );
        if (id < 0) return sol::make_object(s, sol::lua_nil);

        for (int m : hideMats) AttachmentManager::instance().setShapeVis(id, m, false);
        for (int m : showMats) AttachmentManager::instance().setShapeVis(id, m, true);
        if (hasOffset) {
            AttachmentManager::instance().setOffset(
                id, offX, offY, offZ,
                static_cast<s16>(rotX * 182.044f),
                static_cast<s16>(rotY * 182.044f),
                static_cast<s16>(rotZ * 182.044f)
            );
        }
        return sol::make_object(s, id);
    };

    attach["detach"] = [](int id) {
        AttachmentManager::instance().detach(id);
    };

    attach["detach_all"] = [](void* actor) {
        if (actor) AttachmentManager::instance().detachAll(actor);
    };

    attach["is_ready"] = [](int id) -> bool {
        return AttachmentManager::instance().isReady(id);
    };

    attach["set_shape_vis"] = [](int id, int matIdx, bool visible) -> bool {
        return AttachmentManager::instance().setShapeVis(id, matIdx, visible);
    };

    sol::stack::push(L, attach);
    return 1;
}

} // namespace cr::mod::api

