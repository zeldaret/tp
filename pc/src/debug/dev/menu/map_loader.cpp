#include "cr/debug/dev/map_loader.hpp"
#include "cr/debug/dev/warp_targets.hpp"
#include "d/d_com_inf_game.h"
#include "f_op/f_op_actor.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <algorithm>

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
#include "rainfall/dev/console.h"
#include "imgui.h"
#endif

namespace cr::dev::map {

namespace {

std::string classifyStage(const std::string& id) {
    if (id.rfind("D_MN", 0) == 0) return "Dungeons";
    if (id.rfind("D_SB", 0) == 0) return "Caves & Grottos";
    if (id.rfind("F_SP", 0) == 0) return "Overworld";
    if (id.rfind("R_SP", 0) == 0) return "Interiors";
    if (id.rfind("S_MV", 0) == 0) return "Cutscenes";
    return "Other";
}

} // namespace

CurrentWarpState getCurrentState() {
    CurrentWarpState state;
    const char* curStage = dComIfGp_getStartStageName();
    if (curStage) {
        state.stage = curStage;
        const char* friendly = cr::dev::warptargets::StageName(curStage);
        if (friendly) state.friendlyStage = friendly;
    }
    state.startRoom = dComIfGp_getStartStageRoomNo();
    state.startSpawn = dComIfGp_getStartStagePoint();
    state.startLayer = dComIfGp_getStartStageLayer();

    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    state.liveRoom = player ? player->current.roomNo : -1;
    return state;
}

std::vector<StageItem> getStages() {
    int numStages = 0;
    const auto* stages = cr::dev::warptargets::Stages(&numStages);
    std::vector<StageItem> list;
    list.reserve(numStages);
    for (int i = 0; i < numStages; i++) {
        StageItem item;
        item.id = stages[i].id ? stages[i].id : "";
        item.name = stages[i].name ? stages[i].name : item.id;
        item.category = classifyStage(item.id);
        list.push_back(std::move(item));
    }
    return list;
}

StageScanData getStageScan(const char* stageId) {
    StageScanData result;
    if (!stageId || !stageId[0]) return result;

    result.stageId = stageId;
    const cr::dev::warptargets::ScanResult* mapScan = cr::dev::warptargets::Scan(stageId);

    if (!mapScan || !mapScan->valid) {
        return result;
    }
    result.valid = true;

    for (int roomIndex = 0; roomIndex < mapScan->roomCount; roomIndex++) {
        const cr::dev::warptargets::RoomInfo& roomInfo = mapScan->rooms[roomIndex];
        const char* roomName = cr::dev::warptargets::RoomName(stageId, roomInfo.roomNo);

        RoomItem room;
        room.roomNo = roomInfo.roomNo;
        room.name = roomName ? roomName : ("Room " + std::to_string(roomInfo.roomNo));
        room.defaultSpawn = cr::dev::warptargets::DefaultSpawn(stageId, roomInfo.roomNo);
        room.forcedLayer = cr::dev::warptargets::ForcedLayer(stageId, roomInfo.roomNo);
        room.isBuggy = roomName && strstr(roomName, "(BUG)");

        for (int layerIndex = 0; layerIndex < roomInfo.layerCount; layerIndex++) {
            const auto& layerInfo = roomInfo.layers[layerIndex];
            const char* layerName = cr::dev::warptargets::LayerName(stageId, roomInfo.roomNo, layerInfo.layerNo);

            RoomLayerItem layer;
            layer.layerNo = layerInfo.layerNo;
            layer.name = layerName ? layerName : ("Layer " + std::to_string(layerInfo.layerNo));
            layer.isBuggy = layerName && strstr(layerName, "BUG");
            layer.spawns.assign(layerInfo.spawns, layerInfo.spawns + layerInfo.spawnCount);
            room.layers.push_back(std::move(layer));
        }
        result.rooms.push_back(std::move(room));
    }
    return result;
}

void executeWarp(const char* stage, int room, int spawn, int layer) {
    if (!stage || !stage[0]) return;
    dComIfGp_setNextStage(stage, static_cast<s16>(spawn), static_cast<s8>(room), static_cast<s8>(layer));
}

void executeWarp(const DevMapRoomWarp* warp) {
    if (!warp) return;
    executeWarp(warp->stage, warp->room, warp->spawn, warp->layer);
}

bool resolveRoomWarp(const char* stageId, int roomNo, DevMapRoomWarp* out) {
    if (!stageId || !out) return false;

    const cr::dev::warptargets::ScanResult* mapScan = cr::dev::warptargets::Scan(stageId);
    if (!mapScan || !mapScan->valid) return false;

    for (int ri = 0; ri < mapScan->roomCount; ri++) {
        const cr::dev::warptargets::RoomInfo& roomInfo = mapScan->rooms[ri];
        if (roomInfo.roomNo != roomNo) continue;

        const char* roomName = cr::dev::warptargets::RoomName(stageId, roomNo);
        if (roomName && strstr(roomName, "(BUG)")) return false;

        int warpLayer = 0;
        int warpSpawn = 0;
        int forcedLayer = cr::dev::warptargets::ForcedLayer(stageId, roomNo);
        if (forcedLayer != -1) {
            warpLayer = forcedLayer;
            warpSpawn = cr::dev::warptargets::DefaultSpawn(stageId, roomNo);
        } else if (roomInfo.layerCount > 0) {
            warpLayer = roomInfo.layers[0].layerNo;
            int defSpawn = cr::dev::warptargets::DefaultSpawn(stageId, roomNo);
            bool foundSpawn = false;
            for (int si = 0; si < roomInfo.layers[0].spawnCount; si++) {
                if (roomInfo.layers[0].spawns[si] == defSpawn) {
                    warpSpawn = defSpawn;
                    foundSpawn = true;
                    break;
                }
            }
            if (!foundSpawn && roomInfo.layers[0].spawnCount > 0) {
                warpSpawn = roomInfo.layers[0].spawns[0];
            }
        }

        strncpy(out->stage, stageId, sizeof(out->stage) - 1);
        out->stage[sizeof(out->stage) - 1] = '\0';
        out->room = roomNo;
        out->spawn = warpSpawn;
        out->layer = warpLayer;
        return true;
    }
    return false;
}

int buildRoomWarpList(const char* const* stages, int stageCount, DevMapRoomWarp* out, int maxOut) {
    if (!stages || !out || maxOut <= 0) return 0;

    int count = 0;
    for (int si = 0; si < stageCount; si++) {
        const cr::dev::warptargets::ScanResult* mapScan = cr::dev::warptargets::Rescan(stages[si]);
        if (!mapScan || !mapScan->valid) continue;

        for (int ri = 0; ri < mapScan->roomCount && count < maxOut; ri++) {
            DevMapRoomWarp warp = {};
            if (resolveRoomWarp(stages[si], mapScan->rooms[ri].roomNo, &warp)) {
                out[count++] = warp;
            }
        }
    }
    return count;
}

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

namespace {
bool showSceneChanger = false;
}

void drawSceneChangerPanel(void) {
    if (!showSceneChanger) return;

    ImGui::SetNextWindowPos(ImVec2(150, 80), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(460, 500), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Map Loader", &showSceneChanger)) {
        CurrentWarpState cur = getCurrentState();

        ImGui::TextColored(ImVec4(0.4f,0.75f,1,1), "Warp-in values (frozen at load):");
        char stageBuf[32]; snprintf(stageBuf, sizeof(stageBuf), "%s", cur.stage.c_str());
        char roomBuf[16];  snprintf(roomBuf,  sizeof(roomBuf),  "%d", cur.startRoom);
        char spawnBuf[16]; snprintf(spawnBuf, sizeof(spawnBuf), "%d", cur.startSpawn);
        char layerBuf[16]; snprintf(layerBuf, sizeof(layerBuf), "%d", cur.startLayer);
        char liveRoomBuf[16]; snprintf(liveRoomBuf, sizeof(liveRoomBuf), "%d", cur.liveRoom);
        ImGuiInputTextFlags ro = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_AutoSelectAll;
        ImGui::Text("Stage:"); ImGui::SameLine(90);
        ImGui::SetNextItemWidth(140); ImGui::InputText("##curStage", stageBuf, sizeof(stageBuf), ro);
        if (!cur.friendlyStage.empty()) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.7f,0.7f,1,1), "%s", cur.friendlyStage.c_str()); }
        ImGui::Text("Start Room:");  ImGui::SameLine(90);
        ImGui::SetNextItemWidth(60); ImGui::InputText("##curRoom",  roomBuf,  sizeof(roomBuf),  ro);
        ImGui::Text("Start Spawn:"); ImGui::SameLine(90);
        ImGui::SetNextItemWidth(60); ImGui::InputText("##curSpawn", spawnBuf, sizeof(spawnBuf), ro);
        ImGui::Text("Start Layer:"); ImGui::SameLine(90);
        ImGui::SetNextItemWidth(60); ImGui::InputText("##curLayer", layerBuf, sizeof(layerBuf), ro);
        ImGui::TextColored(ImVec4(0.6f,1,0.6f,1), "Live Room:");
        ImGui::SameLine(90); ImGui::SetNextItemWidth(60);
        ImGui::InputText("##mlLiveRoom", liveRoomBuf, sizeof(liveRoomBuf), ro);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f,0.5f,0.5f,1), "(updates live)");
        if (ImGui::Button("Copy all##here")) {
            char all[160];
            snprintf(all, sizeof(all), "%s  Room=%d  Spawn=%d  Layer=%d%s%s",
                     stageBuf, cur.startRoom, cur.startSpawn, cur.startLayer,
                     cur.friendlyStage.empty() ? "" : "  ", cur.friendlyStage.c_str());
            ImGui::SetClipboardText(all);
        }
        ImGui::SameLine();
        if (ImGui::Button("Copy warp##here")) {
            char cmd[96];
            snprintf(cmd, sizeof(cmd), "warp %s %d %d %d", stageBuf, cur.startRoom, cur.startSpawn, cur.startLayer);
            ImGui::SetClipboardText(cmd);
        }
        ImGui::Separator();

        int numStageNames = 0;
        const auto* stageNames = cr::dev::warptargets::Stages(&numStageNames);

        static char filterBuf[32] = "";
        static char selectedStage[16] = "";
        static int warpRoom = 0, warpSpawn = 0, warpLayer = -1;
        static int selectedQuickRoomNo = -1;

        if (!selectedStage[0]) {
            bool picked = false;
            if (!cur.stage.empty()) {
                for (int i = 0; i < numStageNames; i++) {
                    if (strcmp(stageNames[i].id, cur.stage.c_str()) == 0) {
                        strncpy(selectedStage, cur.stage.c_str(), sizeof(selectedStage) - 1);
                        selectedStage[sizeof(selectedStage) - 1] = '\0';
                        picked = true;
                        break;
                    }
                }
            }
            if (!picked && numStageNames > 0) {
                strncpy(selectedStage, stageNames[0].id, sizeof(selectedStage) - 1);
                selectedStage[sizeof(selectedStage) - 1] = '\0';
            }
            if (selectedStage[0]) {
                cr::dev::warptargets::Rescan(selectedStage);
            }
        }

        ImGui::SetNextItemWidth(200);
        ImGui::InputTextWithHint("##filter", "Search stages...", filterBuf, sizeof(filterBuf));
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.5f,0.5f,0.5f,1), "(%d stages)", numStageNames);
        ImGui::SameLine();
        if (selectedStage[0] && ImGui::Button("Rescan")) {
            cr::dev::warptargets::Rescan(selectedStage);
        }

        const float lineH = ImGui::GetTextLineHeightWithSpacing();
        const float minVisibleRows = 13.0f;
        const float minListHeight = minVisibleRows * lineH + 12.0f;
        const float bottomSectionReserve = lineH * 8.0f;
        float listHeight = ImGui::GetContentRegionAvail().y - bottomSectionReserve;
        if (listHeight < minListHeight) {
            listHeight = minListHeight;
        }

        ImGui::BeginChild("##stageList", ImVec2(240, listHeight), true);
        for (int i = 0; i < numStageNames; i++) {
            const char* id = stageNames[i].id;
            const char* name = stageNames[i].name;

            if (filterBuf[0]) {
                char lowerFilter[32], lowerName[64], lowerId[16];
                strncpy(lowerFilter, filterBuf, 31);
                lowerFilter[31] = '\0';
                strncpy(lowerName, name ? name : "", 63);
                lowerName[63] = '\0';
                strncpy(lowerId, id, 15);
                lowerId[15] = '\0';
                for (char* p = lowerFilter; *p; p++) *p = (char)tolower(*p);
                for (char* p = lowerName; *p; p++) *p = (char)tolower(*p);
                for (char* p = lowerId; *p; p++) *p = (char)tolower(*p);
                if (!strstr(lowerName, lowerFilter) && !strstr(lowerId, lowerFilter))
                    continue;
            }

            char label[128];
            if (name) {
                snprintf(label, sizeof(label), "%s (%s)", name, id);
            } else {
                snprintf(label, sizeof(label), "%s", id);
            }
            
            bool selected = strcmp(selectedStage, id) == 0;
            if (ImGui::Selectable(label, selected)) {
                strncpy(selectedStage, id, sizeof(selectedStage) - 1);
                selectedStage[sizeof(selectedStage) - 1] = '\0';
                warpRoom = 0; warpSpawn = 0;
                selectedQuickRoomNo = -1;
                cr::dev::warptargets::Rescan(id);
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("##roomList", ImVec2(0, listHeight), true);
        if (selectedStage[0]) {
            const cr::dev::warptargets::ScanResult* mapScan = cr::dev::warptargets::Scan(selectedStage);
            if (mapScan && mapScan->valid && strcmp(mapScan->stageId, selectedStage) == 0) {
                ImGui::TextColored(ImVec4(0.75f, 0.85f, 1.0f, 1.0f), "Quick room warps (%d)", mapScan->roomCount);
                for (int ri = 0; ri < mapScan->roomCount; ri++) {
                    const cr::dev::warptargets::RoomInfo& roomInfo = mapScan->rooms[ri];

                    const char* roomName = cr::dev::warptargets::RoomName(selectedStage, roomInfo.roomNo);
                    if (roomName && strstr(roomName, "(BUG)")) continue;
                    
                    ImGui::PushID(roomInfo.roomNo);
                    char roomLabel[64];
                    if (roomName) {
                        snprintf(roomLabel, sizeof(roomLabel), "%s", roomName);
                    } else {
                        snprintf(roomLabel, sizeof(roomLabel), "Room %d", roomInfo.roomNo);
                    }
                    
                    bool isSelected = (selectedQuickRoomNo == roomInfo.roomNo);
                    int forcedLayer = cr::dev::warptargets::ForcedLayer(selectedStage, roomInfo.roomNo);

                    static int s_roomLayerIndices[64] = {0};
                    static char s_lastStageForLayers[16] = "";
                    if (strcmp(s_lastStageForLayers, selectedStage) != 0) {
                        strncpy(s_lastStageForLayers, selectedStage, 15);
                        memset(s_roomLayerIndices, 0, sizeof(s_roomLayerIndices));
                    }

                    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
                    if (ImGui::Selectable(roomLabel, isSelected, ImGuiSelectableFlags_AllowOverlap, ImVec2(0, 18))) {
                        selectedQuickRoomNo = roomInfo.roomNo;
                        warpRoom = roomInfo.roomNo;

                        if (forcedLayer != -1) {
                            warpLayer = forcedLayer;
                        } else if (roomInfo.layerCount > 0) {
                            int li = s_roomLayerIndices[ri];
                            if (li >= roomInfo.layerCount) li = 0;
                            warpLayer = roomInfo.layers[li].layerNo;
                        } else {
                            warpLayer = 0;
                        }

                        if (roomInfo.layerCount > 0) {
                            int li = (forcedLayer != -1) ? 0 : s_roomLayerIndices[ri];
                            if (li >= roomInfo.layerCount) li = 0;
                            
                            int defSpawn = cr::dev::warptargets::DefaultSpawn(selectedStage, roomInfo.roomNo);
                            bool foundSpawn = false;
                            for (int si = 0; si < roomInfo.layers[li].spawnCount; si++) {
                                if (roomInfo.layers[li].spawns[si] == defSpawn) {
                                    warpSpawn = defSpawn;
                                    foundSpawn = true;
                                    break;
                                }
                            }
                            if (!foundSpawn && roomInfo.layers[li].spawnCount > 0) {
                                warpSpawn = roomInfo.layers[li].spawns[0];
                            }
                        }
                    }
                    ImGui::PopStyleVar();
                    
                    if (forcedLayer != -1) {
                        ImGui::SameLine(125);
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
                        const char* lName = cr::dev::warptargets::LayerName(selectedStage, roomInfo.roomNo, forcedLayer);
                        if (lName) {
                            ImGui::Text("%s", lName);
                        } else {
                            ImGui::Text("Layer %d", forcedLayer);
                        }
                        s_roomLayerIndices[ri] = 0;
                    } else if (roomInfo.layerCount > 1) {
                        ImGui::SameLine(125);
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
                        ImGui::SetNextItemWidth(100);
                        
                        char comboLabel[32];
                        snprintf(comboLabel, sizeof(comboLabel), "##layer_%d", ri);
                        
                        const char* layerLabels[15];
                        char layerNames[15][32];
                        for (int li = 0; li < roomInfo.layerCount; li++) {
                            int lNo = roomInfo.layers[li].layerNo;
                            const char* lName = cr::dev::warptargets::LayerName(selectedStage, roomInfo.roomNo, lNo);
                            if (lName) {
                                snprintf(layerNames[li], 32, "%s", lName);
                            } else {
                                snprintf(layerNames[li], 32, "Layer %d", lNo);
                            }
                            layerLabels[li] = layerNames[li];
                        }

                        if (s_roomLayerIndices[ri] >= roomInfo.layerCount) s_roomLayerIndices[ri] = 0;
                        
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 0));
                        if (ImGui::Combo(comboLabel, &s_roomLayerIndices[ri], layerLabels, roomInfo.layerCount)) {
                            if (isSelected) {
                                warpLayer = roomInfo.layers[s_roomLayerIndices[ri]].layerNo;
                            }
                        }
                        ImGui::PopStyleVar();
                    } else if (roomInfo.layerCount == 1) {
                        ImGui::SameLine(125);
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
                        int lNo = roomInfo.layers[0].layerNo;
                        const char* lName = cr::dev::warptargets::LayerName(selectedStage, roomInfo.roomNo, lNo);
                        if (lName) {
                            ImGui::Text("%s", lName);
                        } else {
                            ImGui::Text("L%d", lNo);
                        }
                        s_roomLayerIndices[ri] = 0;
                    }

                    ImGui::SameLine(230);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 0));
                    
                    int li = s_roomLayerIndices[ri];
                    int currentLNo = (forcedLayer != -1) ? forcedLayer : ((li < roomInfo.layerCount) ? roomInfo.layers[li].layerNo : 0);
                    const char* currentLName = cr::dev::warptargets::LayerName(selectedStage, roomInfo.roomNo, currentLNo);
                    bool isLayerBuggy = (currentLName && strstr(currentLName, "BUG"));

                    if (isLayerBuggy) {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.1f, 0.1f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.1f, 0.1f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.3f, 0.1f, 0.1f, 1.0f));
                        ImGui::Button("BUG", ImVec2(50, 18));
                        ImGui::PopStyleColor(3);
                    } else {
                        if (ImGui::Button("Warp", ImVec2(50, 18))) {
                            selectedQuickRoomNo = roomInfo.roomNo;
                            warpRoom = roomInfo.roomNo;
                            int defSpawn = cr::dev::warptargets::DefaultSpawn(selectedStage, roomInfo.roomNo);
                            rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "Warping: Stage=%s Room=%d DefaultSpawn=%d", selectedStage, roomInfo.roomNo, defSpawn);
                            
                            int li_warp = s_roomLayerIndices[ri];
                            if (forcedLayer != -1) {
                                warpLayer = forcedLayer;
                                warpSpawn = defSpawn;
                            } else if (li_warp < roomInfo.layerCount) {
                                const cr::dev::warptargets::LayerInfo& layer = roomInfo.layers[li_warp];
                                warpLayer = layer.layerNo;
                                warpSpawn = defSpawn;
                            } else {
                                warpLayer = 0;
                                warpSpawn = defSpawn;
                            }
                            
                            executeWarp(selectedStage, warpRoom, warpSpawn, warpLayer);
                            rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Success, "Warping: %s R%d S%d L%d", selectedStage, warpRoom, warpSpawn, warpLayer);
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopID();
                }
            }
        } else {
            ImGui::TextColored(ImVec4(0.5f,0.5f,0.5f,1), "Select a stage from the list");
        }
        ImGui::EndChild();

        ImGui::Separator();
        bool canWarp = selectedStage[0] != 0;
        if (!canWarp) ImGui::BeginDisabled();
        ImGui::TextUnformatted("Custom:");
        float customTopY = ImGui::GetCursorPosY();
        ImGui::BeginGroup();
        ImGui::Text("Room");
        ImGui::SameLine(170);
        ImGui::SetNextItemWidth(90);
        ImGui::InputInt("##room_inline", &warpRoom, 1, 1);
        if (warpRoom < 0) warpRoom = 0;
        ImGui::Text("Spawn");
        ImGui::SameLine(170);
        ImGui::SetNextItemWidth(90);
        ImGui::InputInt("##spawn_inline", &warpSpawn, 1, 1);
        if (warpSpawn < 0) warpSpawn = 0;
        ImGui::Text("Layer");
        ImGui::SameLine(170);
        ImGui::SetNextItemWidth(90);
        ImGui::InputInt("##layer_inline", &warpLayer, 1, 1);
        if (warpLayer < -1) warpLayer = -1;
        if (warpLayer > 14) warpLayer = 14;
        ImGui::EndGroup();

        const float customBottomY = ImGui::GetCursorPosY();
        const float customGroupHeight = customBottomY - customTopY;
        const float customBtnHeight = 54.0f;
        float customBtnY = customTopY + (customGroupHeight - customBtnHeight) * 0.5f;
        if (customBtnY < customTopY) customBtnY = customTopY;
        ImGui::SameLine(280);
        ImGui::SetCursorPosY(customBtnY);
        if (ImGui::Button("Warp##custom", ImVec2(96, customBtnHeight))) {
            executeWarp(selectedStage, warpRoom, warpSpawn, warpLayer);
            rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Success, "Warping: %s R%d S%d L%d", selectedStage, warpRoom, warpSpawn, warpLayer);
        }
        if (!canWarp) ImGui::EndDisabled();
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.75f, 0.85f, 1.0f, 1.0f), "Manual stage warp");
        static char manualBuf[16] = "";
        ImGui::SetNextItemWidth(170);
        ImGui::InputTextWithHint("##manual", "Manual ID", manualBuf, sizeof(manualBuf));
        ImGui::SameLine();
        if (manualBuf[0] && ImGui::Button("Go##manual")) {
            executeWarp(manualBuf, warpRoom, warpSpawn, warpLayer);
        }
    }
    ImGui::End();
}

void cmdWarp(int argc, const char** argv) {
    if (argc < 2) {
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "Usage: warp <stage> [room] [spawn] [layer]");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "=== Overworld ===");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  F_SP102  King Bulbin       F_SP103  Ordon Village");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  F_SP104  Ordon Spring      F_SP108  Faron Woods");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  F_SP109  HF South          F_SP110  HF East");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  F_SP116  Castle Town       F_SP121  Lake Hylia");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  F_SP200  Kakariko          F_SP113  Zora's Domain");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Info, "=== Dungeons ===");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  D_MN05   Forest Temple     D_MN06   Goron Mines");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  D_MN07   Lakebed Temple    D_MN08   Arbiter's Grounds");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  D_MN09   Snowpeak Ruins    D_MN10   Temple of Time");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  D_MN11   City in the Sky   D_MN11B  Palace of Twilight");
        rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Text, "  R_SP301  Hyrule Castle");
        return;
    }
    const char* stage = argv[1];
    int room = (argc > 2) ? atoi(argv[2]) : 0;
    int spawn = (argc > 3) ? atoi(argv[3]) : 0;
    int layer = (argc > 4) ? atoi(argv[4]) : -1;
    rainfall::dev::consolePrint(rainfall::dev::ConsoleOutputType::Success, "Warping to %s room=%d spawn=%d layer=%d", stage, room, spawn, layer);
    executeWarp(stage, room, spawn, layer);
}

void drawSceneChangerMenuItem(void) {
    ImGui::MenuItem("Map Loader", nullptr, &showSceneChanger);
}

#endif

} // namespace cr::dev::map
