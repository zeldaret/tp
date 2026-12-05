#include "rainfall/dev/overlay.h"

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include "imgui.h"

#include "d/d_com_inf_game.h"
#include "d/actor/d_a_player.h"
#include "d/d_s_menu.h"
#include "d/d_kankyo.h"
#include "cr/debug/dev/map_loader.hpp"
#include "cr/debug/dev/cutscene_player.hpp"
#include "cr/debug/dev/save_states.hpp"
#include "cr/core/config/config.hpp"
#include "cr/debug/dev/frame_control.hpp"

namespace {
    static bool s_showCheatsPanel = false;
    static bool s_showInputConfigPanel = false;
    static bool s_infiniteRupees = false;
}

static s16 lifeMaxQuarters(void) {
    return (dComIfGs_getMaxLife() / 5) * 4;
}

static void applyStickyCheats(void) {
    if (s_infiniteRupees) {
        dComIfGs_setRupee(dComIfGs_getRupeeMax());
    }
    if (g_cheatInvincible) {
        dComIfGs_setLife(lifeMaxQuarters());
    }
}

static void drawCheatsPanel(void) {
    applyStickyCheats();

    if (!s_showCheatsPanel) return;

    ImGui::SetNextWindowPos(ImVec2(10, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 280), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Cheats", &s_showCheatsPanel)) {
        ImGui::TextUnformatted("Health");
        int lifeMax = lifeMaxQuarters();
        int life = dComIfGs_getLife();
        ImGui::Text("%d / %d (quarter hearts)", life, lifeMax);
        if (ImGui::SliderInt("##life", &life, 0, lifeMax)) {
            dComIfGs_setLife((s16) life);
        }
        if (ImGui::Button("Full heal")) {
            dComIfGs_setLife(lifeMax);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Invincible", &g_cheatInvincible);

        ImGui::Separator();
        ImGui::TextUnformatted("Rupees");
        int rupeeMax = dComIfGs_getRupeeMax();
        int rupees = dComIfGs_getRupee();
        ImGui::Text("%d / %d", rupees, rupeeMax);
        if (ImGui::SliderInt("##rupees", &rupees, 0, rupeeMax)) {
            dComIfGs_setRupee((u16) rupees);
        }
        if (ImGui::Button("Max rupees")) {
            dComIfGs_setRupee(rupeeMax);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Infinite##rupees", &s_infiniteRupees);

        ImGui::Separator();
        ImGui::TextUnformatted("Time of Day");
        float time = dComIfGs_getTime();
        ImGui::Text("%02d:%02d", dKy_getdaytime_hour(), dKy_getdaytime_minute());
        if (ImGui::SliderFloat("##time", &time, 0.0f, 360.0f, "")) {
            dComIfGs_setTime(time);
        }

        ImGui::Separator();
        ImGui::TextUnformatted("Fill Ammo & Lantern Oil");
        if (ImGui::Button("Fill Ammo")) {
            for (int i = 0; i < dSv_player_item_c::BOMB_BAG_MAX; i++) {
                int slot = SLOT_15 + i;
                u8 bombType = dComIfGs_getItem(slot, false);

                if (bombType == dItemNo_NONE_e) {
                    continue;
                } else if (bombType == dItemNo_BOMB_BAG_LV1_e) {
                    dComIfGs_setEmptyBombBagItemIn(dItemNo_NORMAL_BOMB_e, false);
                    bombType = dItemNo_NORMAL_BOMB_e;
                }
                u8 bombMax = dComIfGs_getBombMax(bombType);
                if (bombMax > 0) {
                    dComIfGs_setBombNum(i, bombMax);
                }
            }
            dComIfGs_setArrowNum(dComIfGs_getArrowMax());
            dComIfGs_setPachinkoNum(50);
        }
        ImGui::SameLine();
        if (ImGui::Button("Refill Oil")) {
            dComIfGs_setOil(dComIfGs_getMaxOil());
        }

        ImGui::Separator();
        ImGui::TextUnformatted("Position");
        daPy_py_c *player = daPy_getPlayerActorClass();
        if (player) {
            ImGui::Text("%.1f, %.1f, %.1f",
                        player->current.pos.x, player->current.pos.y, player->current.pos.z);
        } else {
            ImGui::TextUnformatted("no player");
        }
    }
    ImGui::End();
}

static void drawInputConfigPanel(void) {
    if (!s_showInputConfigPanel) return;
    ImGui::SetNextWindowPos(ImVec2(10, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 280), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Input Config", &s_showInputConfigPanel)) {
        if (ImGui::Checkbox("Background Input", &Config::input.background_input)) {
            Config::input.registerWithRainfall();
            Config::WriteConfig();
        }
        ImGui::Separator();
        if (ImGui::Checkbox("Virtual Notches", &Config::input.virtual_notches)) {
            Config::input.registerWithRainfall();
            Config::WriteConfig();
        }
        ImGui::BeginDisabled(!Config::input.virtual_notches);
        if (ImGui::SliderFloat("Intensity", &Config::input.virtual_notch_intensity, 0.0f, 1.0f, "%.2f")) {
            Config::input.registerWithRainfall();
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            Config::WriteConfig();
        }
        ImGui::EndDisabled();
    }
    ImGui::End();
}

void drawMenuItems(void) {
    ImGui::MenuItem("Cheats", nullptr, &s_showCheatsPanel);
    cr::dev::map::drawSceneChangerMenuItem();
    cr::dev::cutscenes::drawMenuItem();
    cr::dev::savestates::drawMenuItem();
    cr::dev::framecontrol::drawMenuItem();

    ImGui::Separator();

    ImGui::MenuItem("Input Config", nullptr, &s_showInputConfigPanel);
}

static void drawHostOverlay(void) {
    drawCheatsPanel();
    cr::dev::map::drawSceneChangerPanel();
    cr::dev::cutscenes::drawPanel();
    cr::dev::savestates::drawPanel();
    cr::dev::framecontrol::drawPanel();
    drawInputConfigPanel();
}

static void registerHostCommands(void) {
    static bool registered = false;
    if (registered) return;
    registered = true;
    cr::dev::cutscenes::registerCommands();
}

namespace {
    struct PcDevOverlayRegistrar {
        PcDevOverlayRegistrar() {
            rainfall::dev::overlaySetHostCallbacks(drawHostOverlay, registerHostCommands, drawMenuItems);
        }
    };

    PcDevOverlayRegistrar g_pcDevOverlayRegistrar;
} // namespace

#endif
