#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include "cr/debug/dev/frame_control.hpp"

#include "cr/core/frames/vdt.hpp"
#include "cr/interp/interp.hpp"

#include "imgui.h"

#include <cstdio>
#include <string>

namespace {
bool showFrameControl = false;
float forcedDt = 0.5f;
constexpr int RATES[] = {30, 32, 40, 48, 60, 64, 80, 96, 120};
}

namespace cr::dev::framecontrol {

void drawPanel(void) {
    if (!showFrameControl) return;

    ImGui::SetNextWindowPos(ImVec2(400, 500), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360, 240), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Frame Control", &showFrameControl)) {
        bool interp = cr::interp::isEnabled();
        if (ImGui::Checkbox("Interpolation", &interp)) {
            cr::interp::setEnabled(interp);
        }

        bool dtOn = cr::vdt::isEnabled();
        if (ImGui::Checkbox("Delta time", &dtOn)) {
            cr::vdt::setEnabled(dtOn);
        }

        ImGui::BeginDisabled(!dtOn);
        int rate = cr::vdt::getRequestedRate();
        if (ImGui::BeginCombo("Tick rate", std::to_string(rate).c_str())) {
            for (int candidate : RATES) {
                if (ImGui::Selectable(std::to_string(candidate).c_str(), candidate == rate)) {
                    cr::vdt::requestSimRate(candidate);
                }
            }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();

        ImGui::SetNextItemWidth(160);
        if (ImGui::InputFloat("DT", &forcedDt, 0.01f, 0.1f, "%.5f")) {
            cr::vdt::setForcedVDT(forcedDt);
            forcedDt = cr::vdt::getForcedVDT();
        }
        for (float preset : {0.0f, 1.0f / 32.0f, 0.25f, 0.5f, 1.0f, 2.0f}) {
            char label[24];
            snprintf(label, sizeof(label), "%.4g", preset);
            if (ImGui::SmallButton(label)) {
                forcedDt = preset;
                cr::vdt::setForcedVDT(forcedDt);
            }
            ImGui::SameLine();
        }
        if (ImGui::SmallButton("Auto")) {
            cr::vdt::clearForcedVDT();
        }

        ImGui::Separator();
        ImGui::Text("Effective DT:   %.5f%s", cr::vdt::get(), cr::vdt::isForcedVDT() ? " (forced)" : "");
        ImGui::Text("Sim rate:       %d", cr::vdt::getSimRate());
        ImGui::Text("FPS:            %.1f", cr::vdt::fps());
    }
    ImGui::End();
}

void drawMenuItem(void) {
    ImGui::MenuItem("Frame Control", nullptr, &showFrameControl);
}

}

#endif
