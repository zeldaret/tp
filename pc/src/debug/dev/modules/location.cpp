#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "rainfall/dev/console.h"

#include "cr/debug/dev/warp_targets.hpp"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_actor.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_actor_iter.h"
#include "f_pc/f_pc_debug_sv.h"

#include "imgui.h"

namespace {
struct RoomActorEntry {
    fpc_ProcID id;
    u16 procName;
    cXyz pos;
};

struct RoomActorList {
    s8 filterRoom;
    RoomActorEntry entries[256];
    int count;
};

const char* lookupStageName(const char* id) {
    return cr::dev::warptargets::StageName(id);
}

static void* locationRoomActorScan(void* actor, void* data) {
    fopAc_ac_c* ac = (fopAc_ac_c*)actor;
    RoomActorList* list = (RoomActorList*)data;

    if (list->filterRoom < 0 || ac->current.roomNo != list->filterRoom) {
        return nullptr;
    }
    if (list->count >= (int)(sizeof(list->entries) / sizeof(list->entries[0]))) {
        return nullptr;
    }

    RoomActorEntry* entry = &list->entries[list->count++];
    entry->id = fopAcM_GetID(ac);
    entry->procName = ac->base().base().profname;
    entry->pos = ac->current.pos;
    return nullptr;
}

static int roomActorEntryCmp(const void* a, const void* b) {
    const RoomActorEntry* ea = (const RoomActorEntry*)a;
    const RoomActorEntry* eb = (const RoomActorEntry*)b;
    const char* na = fpcDbSv_getNameString((s16)ea->procName);
    const char* nb = fpcDbSv_getNameString((s16)eb->procName);
    int cmp = strcmp(na, nb);
    if (cmp != 0) {
        return cmp;
    }
    if (ea->procName < eb->procName) {
        return -1;
    }
    if (ea->procName > eb->procName) {
        return 1;
    }
    return (int)ea->id - (int)eb->id;
}

static void deleteActor(fpc_ProcID actorId) {
    fopAc_ac_c* actor = nullptr;
    if (!fopAcM_SearchByID(actorId, &actor) || actor == nullptr) {
        return;
    }
    fopAcM_delete(actor);
}

static void teleportPlayerToActor(fpc_ProcID actorId) {
    fopAc_ac_c* target = nullptr;
    if (!fopAcM_SearchByID(actorId, &target) || target == nullptr) {
        return;
    }

    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    if (player == nullptr) {
        return;
    }

    s8 room = fopAcM_GetRoomNo(target);
    if (player->current.roomNo != room) {
        fopAcM_SetRoomNo(player, room);
        fopAcM_setRoomLayer(player, room);
    }

    player->current.pos = target->current.pos;
    player->current.pos.y += 50.0f;
    player->current.angle.y = target->current.angle.y;
}

bool showLocation = true;

}

void drawLocationPanel(void) {
    if (!showLocation) return;

    ImGui::SetNextWindowPos(ImVec2(10, 500), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(380, 520), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Location", &showLocation)) {
        const char* stageId  = dComIfGp_getStartStageName();
        const char* friendly = stageId ? lookupStageName(stageId) : nullptr;
        int startRoom  = dComIfGp_getStartStageRoomNo();
        int startSpawn = dComIfGp_getStartStagePoint();
        int startLayer = dComIfGp_getStartStageLayer();
        fopAc_ac_c* playerEarly = dComIfGp_getPlayer(0);
        int liveRoom = playerEarly ? playerEarly->current.roomNo : -1;

        ImGuiInputTextFlags ro = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_AutoSelectAll;
        char stgBuf[32];    snprintf(stgBuf,    sizeof(stgBuf),    "%s", stageId ? stageId : "");
        char liveRoomBuf[16]; snprintf(liveRoomBuf, sizeof(liveRoomBuf), "%d", liveRoom);
        char stgRoom[16];   snprintf(stgRoom,   sizeof(stgRoom),   "%d", startRoom);
        char stgSpawn[16];  snprintf(stgSpawn,  sizeof(stgSpawn),  "%d", startSpawn);
        char stgLayer[16];  snprintf(stgLayer,  sizeof(stgLayer),  "%d", startLayer);

        ImGui::TextColored(ImVec4(1,0.9f,0.5f,1), "Stage");
        ImGui::SameLine(110); ImGui::SetNextItemWidth(140);
        ImGui::InputText("##stg", stgBuf, sizeof(stgBuf), ro);
        if (friendly) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.7f,0.7f,1,1), "%s", friendly); }

        ImGui::TextColored(ImVec4(0.6f,1,0.6f,1), "Live Room");
        ImGui::SameLine(110); ImGui::SetNextItemWidth(60);
        ImGui::InputText("##liveRoom", liveRoomBuf, sizeof(liveRoomBuf), ro);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f,0.5f,0.5f,1), "(updates as you walk)");

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.8f,0.8f,0.8f,1), "Warp-in values (frozen at load):");

        ImGui::Text("Start Room");
        ImGui::SameLine(110); ImGui::SetNextItemWidth(60);
        ImGui::InputText("##stgRoom", stgRoom, sizeof(stgRoom), ro);

        ImGui::Text("Start Spawn");
        ImGui::SameLine(110); ImGui::SetNextItemWidth(60);
        ImGui::InputText("##stgSpawn", stgSpawn, sizeof(stgSpawn), ro);

        ImGui::Text("Start Layer");
        ImGui::SameLine(110); ImGui::SetNextItemWidth(60);
        ImGui::InputText("##stgLayer", stgLayer, sizeof(stgLayer), ro);

        if (ImGui::Button("Copy warp command")) {
            char cmd[96];
            snprintf(cmd, sizeof(cmd), "warp %s %d %d %d",
                     stgBuf, startRoom, startSpawn, startLayer);
            ImGui::SetClipboardText(cmd);
        }
        ImGui::SameLine();
        if (ImGui::Button("Copy stage ID")) {
            ImGui::SetClipboardText(stgBuf);
        }

        ImGui::Separator();

        fopAc_ac_c* player = dComIfGp_getPlayer(0);
        if (player) {
            char plyRoom[16];  snprintf(plyRoom,  sizeof(plyRoom),  "%d", player->current.roomNo);
            char plyAngle[16]; snprintf(plyAngle, sizeof(plyAngle), "%d", player->current.angle.y);
            char plyX[32];     snprintf(plyX,     sizeof(plyX),     "%.4f", player->current.pos.x);
            char plyY[32];     snprintf(plyY,     sizeof(plyY),     "%.4f", player->current.pos.y);
            char plyZ[32];     snprintf(plyZ,     sizeof(plyZ),     "%.4f", player->current.pos.z);

            ImGui::Text("Player Room");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(60);
            ImGui::InputText("##plyRoom", plyRoom, sizeof(plyRoom), ro);

            ImGui::Text("Player Angle");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(80);
            ImGui::InputText("##plyAng", plyAngle, sizeof(plyAngle), ro);

            ImGui::Text("Player X");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            if (ImGui::InputText("##plyX", plyX, sizeof(plyX), ImGuiInputTextFlags_EnterReturnsTrue))
                player->current.pos.x = (float)atof(plyX);

            ImGui::Text("Player Y");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            if (ImGui::InputText("##plyY", plyY, sizeof(plyY), ImGuiInputTextFlags_EnterReturnsTrue))
                player->current.pos.y = (float)atof(plyY);

            ImGui::Text("Player Z");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            if (ImGui::InputText("##plyZ", plyZ, sizeof(plyZ), ImGuiInputTextFlags_EnterReturnsTrue))
                player->current.pos.z = (float)atof(plyZ);

            if (ImGui::Button("Copy player pos")) {
                char buf[64];
                snprintf(buf, sizeof(buf), "%s %s %s", plyX, plyY, plyZ);
                ImGui::SetClipboardText(buf);
            }
            ImGui::SameLine();
            if (ImGui::Button("Copy pos cmd")) {
                char buf[96];
                snprintf(buf, sizeof(buf), "pos %s %s %s", plyX, plyY, plyZ);
                ImGui::SetClipboardText(buf);
            }
        } else {
            ImGui::TextColored(ImVec4(1,0.4f,0.4f,1), "No player actor");
        }

        view_class* cam = (view_class*)dComIfGp_getCamera(0);
        if (cam) {
            char camCenterX[24], camCenterY[24], camCenterZ[24], camX[24], camY[24], camZ[24], camFov[24];
            snprintf(camCenterX, sizeof(camCenterX), "%f", cam->lookat.center.x);
            snprintf(camCenterY, sizeof(camCenterY), "%f", cam->lookat.center.y);
            snprintf(camCenterZ, sizeof(camCenterZ), "%f", cam->lookat.center.z);
            snprintf(camX, sizeof(camX), "%f", cam->lookat.eye.x);
            snprintf(camY, sizeof(camY), "%f", cam->lookat.eye.y);
            snprintf(camZ, sizeof(camZ), "%f", cam->lookat.eye.z);
            snprintf(camFov, sizeof(camFov), "%f", cam->fovy);
            ImGui::Text("Cam center X");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camCenterX", camCenterX, sizeof(camCenterX), ro);
            ImGui::Text("Cam center Y");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camCenterY", camCenterY, sizeof(camCenterY), ro);
            ImGui::Text("Cam center Z");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camCenterZ", camCenterZ, sizeof(camCenterZ), ro);
            ImGui::Text("Cam eye X");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camX", camX, sizeof(camX), ro);
            ImGui::Text("Cam eye Y");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camY", camY, sizeof(camY), ro);
            ImGui::Text("Cam eye Z");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camZ", camZ, sizeof(camZ), ro);
            ImGui::Text("Cam FOV");
            ImGui::SameLine(110); ImGui::SetNextItemWidth(100);
            ImGui::InputText("##camFOV", camFov, sizeof(camFov), ro);
        }

        ImGui::Separator();

        RoomActorList roomActors = {};
        roomActors.filterRoom = liveRoom;
        fopAcIt_Judge((fopAcIt_JudgeFunc)locationRoomActorScan, &roomActors);
        if (roomActors.count > 1) {
            qsort(roomActors.entries, roomActors.count, sizeof(RoomActorEntry), roomActorEntryCmp);
        }

        ImGui::TextColored(ImVec4(0.7f, 0.9f, 0.7f, 1), "Actors in room %d (%d)", liveRoom, roomActors.count);
        ImGui::BeginChild("##roomActors", ImVec2(0, 200), true);
        if (roomActors.count == 0) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "(no actors in this room)");
        } else {
            const float teleportWidth = 72.0f;
            const float deleteWidth   = 60.0f;
            for (int i = 0; i < roomActors.count; i++) {
                const RoomActorEntry& entry = roomActors.entries[i];
                const char* procLabel = fpcDbSv_getNameString((s16)entry.procName);

                ImGui::PushID((int)entry.id);
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(procLabel);
                float buttonsWidth = teleportWidth + deleteWidth + ImGui::GetStyle().ItemSpacing.x;
                ImGui::SameLine();
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonsWidth);
                if (ImGui::Button("Teleport", ImVec2(teleportWidth, 0))) {
                    teleportPlayerToActor(entry.id);
                }
                ImGui::SameLine();

                if (ImGui::Button("Delete", ImVec2(deleteWidth, 0))) {
                    deleteActor(entry.id);
                    ImGui::PopID();
                    break;
                }

                ImGui::PopID();
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

struct ActorCountData { int count; int maxReport; };

static void* actorListJudge(void* actor, void* data) {
    fopAc_ac_c* ac = (fopAc_ac_c*)actor;
    ActorCountData* d = (ActorCountData*)data;
    if (d->count < d->maxReport) {
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  [%3d] id=%04X name=%04X type=%d pos=(%.0f,%.0f,%.0f) room=%d",
                          d->count, ac->base().base().id, ac->base().base().profname, ac->actor_type,
                          ac->current.pos.x, ac->current.pos.y, ac->current.pos.z, ac->current.roomNo);
    }
    d->count++;
    return nullptr;
}

void cmdActors(int argc, const char** argv) {
    int maxReport = (argc > 1) ? atoi(argv[1]) : 30;
    ActorCountData data = { 0, maxReport };
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "=== Active Actors ===");
    fopAcIt_Judge((fopAcIt_JudgeFunc)actorListJudge, &data);
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "Total: %d actors", data.count);
}

void cmdScene(int argc, const char** argv) {
    (void)argc; (void)argv;
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "Stage: %s  Room: %d  Point: %d  Layer: %d",
                      dComIfGp_getStartStageName(), dComIfGp_getStartStageRoomNo(),
                      dComIfGp_getStartStagePoint(), dComIfGp_getStartStageLayer());
}

#endif
