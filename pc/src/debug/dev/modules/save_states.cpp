#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "rainfall/dev/console.h"
#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
#include "imgui.h"
#endif

#include "d/d_com_inf_game.h"
#include "d/actor/d_a_alink.h"

#include "cr/core/paths.hpp"
#include "cr/debug/dev/save_states.hpp"

namespace {
static const u32 SAVESTATE_MAGIC   = 0x54505353;
static const u32 SAVESTATE_VERSION = 1;
static const int SAVESTATE_SLOTS   = 10;

struct DevSaveState {
    bool       valid;
    char       label[32];
    char       stageName[8];
    s8         roomNo;
    s16        spawnPoint;
    s8         layer;
    cXyz       playerPos;
    s16        playerAngleY;
    cXyz       camEye;
    cXyz       camCenter;
    cXyz       camUp;
    float      camFvy;
    dSv_info_c saveInfo;
};

DevSaveState saveStates[SAVESTATE_SLOTS];
bool showSaveStates = false;
bool suppressWorldChangeOut = false;
cr::dev::savestates::PendingCameraRestore pendingCameraRestore;
}

void saveSaveStatesToDisk(void) {
    const std::string& dir = Paths::GetUserDir().string();
    char path[512];
    snprintf(path, sizeof(path), "%s/save_states.bin", dir.c_str());
    FILE* f = pc_fopen(path, "wb");
    if (!f) return;
    fwrite(&SAVESTATE_MAGIC,   sizeof(u32), 1, f);
    fwrite(&SAVESTATE_VERSION, sizeof(u32), 1, f);
    fwrite(saveStates, sizeof(DevSaveState), SAVESTATE_SLOTS, f);
    fclose(f);
}

static bool doSaveToSlot(int slot) {
    DevSaveState& st = saveStates[slot];
    const char* stageName = dComIfGp_getStartStageName();
    if (!stageName) { rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Error, "savestate: no stage loaded"); return false; }
    strncpy(st.stageName, stageName, 7);
    st.stageName[7] = '\0';
    st.layer = dComIfGp_getStartStageLayer();

    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    if (player) {
        st.roomNo       = player->current.roomNo;
        st.playerPos    = player->current.pos;
        st.playerAngleY = player->current.angle.y;
        dComIfGs_setTurnRestart(player->current.pos, player->current.angle.y, player->current.roomNo, 0);
        view_class* cam = (view_class*)dComIfGp_getCamera(0);
        if (cam) {
            st.camEye    = cam->lookat.eye;
            st.camCenter = cam->lookat.center;
            st.camUp     = cam->lookat.up;
            st.camFvy    = cam->fovy;
        }
    } else {
        st.roomNo = dComIfGp_getStartStageRoomNo();
    }
    st.spawnPoint = -2; // use turnRestart position + camera on load, suppress WORLD_CHANGE_OUT

    dSv_info_c* info = dComIfGs_getSaveInfo();
    if (info) {
        daAlink_c* link = daAlink_getAlinkActorClass();
        if (link) {
            u32 liveMode = 0;
            link->setLastSceneMode(&liveMode);
            info->getRestart().setLastSceneInfo(0.0f, liveMode, 0);
        }
        st.saveInfo = *info;
    }
    if (!st.valid) {
        snprintf(st.label, sizeof(st.label), "Slot %d", slot);
        st.valid = true;
    }
    saveSaveStatesToDisk();
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Success, "Saved state %d: %s r%d (%.0f,%.0f,%.0f)",
                      slot, st.stageName, (int)st.roomNo,
                      st.playerPos.x, st.playerPos.y, st.playerPos.z);
    return true;
}

static bool doLoadFromSlot(int slot) {
    DevSaveState& st = saveStates[slot];
    if (!st.valid) { rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Error, "savestate: slot %d is empty", slot); return false; }
    dSv_info_c* info = dComIfGs_getSaveInfo();
    if (info) {
        *info = st.saveInfo;
    }
    pendingCameraRestore = { true, st.camEye, st.camCenter, st.camUp, st.camFvy };
    suppressWorldChangeOut = true;
    dComIfGp_setSuppressWorldChangeOut(true);
    dComIfGp_setNextStage(st.stageName, (s16)st.spawnPoint, (s8)st.roomNo, (s8)st.layer);
    if (info) {
        info->getRestart().setLastSceneInfo(0.0f, st.saveInfo.getRestart().getLastMode(), 0);
    }
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Success, "Loaded state %d: %s r%d", slot, st.stageName, (int)st.roomNo);
    return true;
}

bool devSaveStateSlotValid(int slot) {
    if (slot < 0 || slot >= SAVESTATE_SLOTS) {
        return false;
    }
    return saveStates[slot].valid;
}

bool devSaveStateGetTarget(int slot, char* out_stage, int* out_room) {
    if (!devSaveStateSlotValid(slot)) {
        return false;
    }
    if (out_stage) {
        memcpy(out_stage, saveStates[slot].stageName, 8);
    }
    if (out_room) {
        *out_room = (int)saveStates[slot].roomNo;
    }
    return true;
}

bool devSaveStateSaveSlot(int slot) {
    if (slot < 0 || slot >= SAVESTATE_SLOTS) {
        return false;
    }
    return doSaveToSlot(slot);
}

bool devSaveStateLoadSlot(int slot) {
    if (slot < 0 || slot >= SAVESTATE_SLOTS) {
        return false;
    }
    return doLoadFromSlot(slot);
}

int devSaveStateSlotCount(void) {
    return SAVESTATE_SLOTS;
}

void cmdSaveState(int argc, const char** argv) {
    if (argc < 3) {
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "Usage: savestate <save|load> <slot 0-9>");
        return;
    }
    int slot = atoi(argv[2]);
    if (slot < 0 || slot >= SAVESTATE_SLOTS) {
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Error, "savestate: slot must be 0-%d", SAVESTATE_SLOTS - 1);
        return;
    }
    if (strcmp(argv[1], "save") == 0) {
        doSaveToSlot(slot);
    } else if (strcmp(argv[1], "load") == 0) {
        doLoadFromSlot(slot);
    } else {
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Error, "savestate: unknown command '%s'", argv[1]);
    }
}

namespace cr::dev::savestates {
#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
void drawPanel(void) {
    if (!showSaveStates) return;

    ImGui::SetNextWindowPos(ImVec2(400, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(520, 380), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Save States", &showSaveStates)) {
        ImGui::End();
        return;
    }

    const char* curStage = dComIfGp_getStartStageName();
    fopAc_ac_c* curPlayer = dComIfGp_getPlayer(0);
    int curRoom = curPlayer ? curPlayer->current.roomNo : dComIfGp_getStartStageRoomNo();
    ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1), "Current: %s  r%d",
                       curStage ? curStage : "???", curRoom);
    ImGui::Separator();

    ImGui::BeginChild("##sslist", ImVec2(0, -40), false);
    for (int i = 0; i < SAVESTATE_SLOTS; i++) {
        DevSaveState& st = saveStates[i];
        ImGui::PushID(i);

        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "[%d]", i);
        ImGui::SameLine(36);

        ImGui::SetNextItemWidth(130);
        if (st.valid) {
            ImGui::InputText("##lbl", st.label, sizeof(st.label));
        } else {
            ImGui::TextDisabled("--- empty ---");
        }
        ImGui::SameLine(175);

        if (st.valid) {
            ImGui::TextColored(ImVec4(0.8f, 1.0f, 0.8f, 1), "%-7s r%-2d sp%-3d",
                               st.stageName, (int)st.roomNo, (int)st.spawnPoint);
        } else {
            ImGui::Dummy(ImVec2(150, 0));
        }
        ImGui::SameLine(340);

        if (ImGui::SmallButton("Save")) {
            doSaveToSlot(i);
        }
        ImGui::SameLine();

        if (!st.valid) ImGui::BeginDisabled();
        if (ImGui::SmallButton("Load")) {
            doLoadFromSlot(i);
        }
        if (!st.valid) ImGui::EndDisabled();
        ImGui::SameLine();

        if (!st.valid) ImGui::BeginDisabled();
        if (ImGui::SmallButton("X")) {
            memset(&st, 0, sizeof(st));
            saveSaveStatesToDisk();
        }
        if (!st.valid) ImGui::EndDisabled();

        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::End();
}

#endif

PendingCameraRestore getPendingCamRestore() {
    return pendingCameraRestore;
}

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
void drawMenuItem(void) {
    ImGui::MenuItem("Save States", nullptr, &showSaveStates);
}
#endif

void loadFromDisk(void) {
    const std::string& dir = Paths::GetUserDir().string();
    char path[512];
    snprintf(path, sizeof(path), "%s/save_states.bin", dir.c_str());
    FILE* f = pc_fopen(path, "rb");
    if (!f) return;
    u32 magic = 0, version = 0;
    fread(&magic,   sizeof(u32), 1, f);
    fread(&version, sizeof(u32), 1, f);
    if (magic == SAVESTATE_MAGIC && version == SAVESTATE_VERSION) {
        fread(saveStates, sizeof(DevSaveState), SAVESTATE_SLOTS, f);
    }
    fclose(f);
}

}