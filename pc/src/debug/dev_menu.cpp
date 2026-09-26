#include "rainfall/dev/overlay.h"

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include "imgui.h"

static bool s_showActorPanel = false;

static void drawActorPanel(void) {
    if (!s_showActorPanel) return;

    ImGui::SetNextWindowPos(ImVec2(10, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360, 420), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Temp", &s_showActorPanel)) {
        ImGui::TextUnformatted("Gulp..");
    }
    ImGui::End();
}

void pcDevDrawMenuItems(void) {
    ImGui::MenuItem("Temp", nullptr, &s_showActorPanel);
}

static void pcDevDrawHostOverlay(void) {
    drawActorPanel();
}

namespace {
struct PcDevOverlayRegistrar {
    PcDevOverlayRegistrar() {
        rfDevOverlaySetHostCallbacks(pcDevDrawHostOverlay, nullptr, pcDevDrawMenuItems);
    }
};
PcDevOverlayRegistrar g_pcDevOverlayRegistrar;
} // namespace

#else

void pcDevDrawMenuItems(void) {}

#endif
