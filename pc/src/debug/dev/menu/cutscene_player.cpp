#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include <algorithm>
#include <ctype.h>

#include "rainfall/dev/console.h"
#include "imgui.h"

#include "cr/debug/dev/cutscene_player.hpp"
#include "cr/debug/dev/cutscene_targets.hpp"
#include "cr/debug/dev/warp_targets.hpp"

#include "d/d_com_inf_game.h"

namespace {
    using cr::dev::cutscenetargets::Cutscene;

    bool showCutscenePlayer = false;

    bool containsIgnoreCase(const char *text, const char *needle) {
        if (!text) return false;
        for (const char *start = text; *start; start++) {
            const char *a = start;
            const char *b = needle;
            while (*a && *b && tolower((unsigned char) *a) == tolower((unsigned char) *b)) {
                a++;
                b++;
            }
            if (!*b) return true;
        }
        return false;
    }

    bool matchesFilter(const Cutscene &cutscene, const char *filter) {
        if (!filter[0]) return true;
        return containsIgnoreCase(cutscene.event, filter)
               || containsIgnoreCase(cutscene.label, filter)
               || containsIgnoreCase(cutscene.stage, filter)
               || containsIgnoreCase(cr::dev::warptargets::StageName(cutscene.stage), filter)
               || containsIgnoreCase(cr::dev::warptargets::RoomName(cutscene.stage, cutscene.room), filter);
    }

    void playCutscene(const Cutscene &cutscene) {
        if (cutscene.gateSwitch < 0x80) {
            if (dComIfGp_getStageStagInfo()) {
                dComIfGs_offStageSwitch(cutscene.saveTable, cutscene.gateSwitch);
            } else {
                dComIfGs_offSaveSwitch(cutscene.saveTable, cutscene.gateSwitch);
            }
        }
        dComIfGp_setNextStage(cutscene.stage, (s16) cutscene.spawn, (s8) cutscene.room, (s8) cutscene.layer);
        rfDevConsolePrint(RF_CON_SUCCESS, "Playing %s: %s R%d S%d L%d", cutscene.event, cutscene.stage,
                          cutscene.room, cutscene.spawn, cutscene.layer);
    }

    void cmdCutscene(int argc, const char **argv) {
        if (argc < 2) {
            rfDevConsolePrint(RF_CON_INFO, "Usage: cutscene <event> [stage]");
            return;
        }
        const Cutscene *cutscene = cr::dev::cutscenetargets::FindCutscene(argv[1], argc > 2 ? argv[2] : nullptr);
        if (!cutscene) {
            rfDevConsolePrint(RF_CON_ERROR, "Unknown cutscene: %s", argv[1]);
            return;
        }
        if (cutscene->disabled) {
            rfDevConsolePrint(RF_CON_ERROR, "%s is disabled", cutscene->event);
            return;
        }
        playCutscene(*cutscene);
    }
} // namespace

namespace cr::dev::cutscenes {
    void drawPanel(void) {
        if (!showCutscenePlayer) return;

        ImGui::SetNextWindowPos(ImVec2(180, 100), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(640, 500), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Cutscene Player", &showCutscenePlayer)) {
            int count = 0;
            const Cutscene *cutscenes = cr::dev::cutscenetargets::Cutscenes(&count);
            const int enabledCount = (int) std::count_if(cutscenes, cutscenes + count, [](const Cutscene &cutscene) { return !cutscene.disabled; });

            static char filterBuf[32] = "";
            ImGui::SetNextItemWidth(200);
            ImGui::InputTextWithHint("##filter", "Search cutscenes...", filterBuf, sizeof(filterBuf));
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "(%d cutscenes)", enabledCount);

            ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                                    ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable;
            if (ImGui::BeginTable("##cutscenes", 4, flags)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 40);
                ImGui::TableSetupColumn("Cutscene", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Stage Room Spawn Layer", ImGuiTableColumnFlags_WidthFixed, 170);
                ImGui::TableHeadersRow();

                for (int i = 0; i < count; i++) {
                    const Cutscene &cutscene = cutscenes[i];
                    if (cutscene.disabled || !matchesFilter(cutscene, filterBuf)) continue;

                    ImGui::PushID(i);
                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    if (ImGui::SmallButton("Play")) {
                        playCutscene(cutscene);
                    }

                    ImGui::TableNextColumn();
                    if (cutscene.label[0]) {
                        ImGui::Text("%s", cutscene.label);
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "(%s)", cutscene.event);
                    } else {
                        ImGui::Text("%s", cutscene.event);
                    }

                    ImGui::TableNextColumn();
                    const char *stageName = cr::dev::warptargets::StageName(cutscene.stage);
                    const char *roomName = cr::dev::warptargets::RoomName(cutscene.stage, cutscene.room);
                    if (roomName) {
                        ImGui::Text("%s / %s", stageName ? stageName : cutscene.stage, roomName);
                    } else {
                        ImGui::Text("%s / Room %d", stageName ? stageName : cutscene.stage, cutscene.room);
                    }

                    ImGui::TableNextColumn();
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "%s R%d S%d L%d", cutscene.stage,
                                       cutscene.room, cutscene.spawn, cutscene.layer);

                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
        }
        ImGui::End();
    }

    void drawMenuItem(void) {
        ImGui::MenuItem("Cutscene Player", nullptr, &showCutscenePlayer);
    }

    void registerCommands(void) {
        rfDevConsoleRegisterCommand("cutscene", "Play a cutscene (cutscene <event> [stage])", cmdCutscene);
    }
} // namespace cr::dev::cutscenes

#endif
