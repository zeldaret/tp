#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

#include "cr/debug/dev/frame_control.hpp"

#include "cr/core/frames/vdt.hpp"
#include "cr/core/paths.hpp"
#include "cr/interp/interp.hpp"

#include "imgui.h"

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>

#include <cstdio>
#include <string>

namespace {
bool showFrameControl = false;
float forcedDt = 0.5f;
constexpr int RATES[] = {30, 32, 40, 48, 60, 64, 80, 96, 120};

enum class BindType : int { None, Key, Button, Trigger };

struct ToggleBind {
    BindType type = BindType::None;
    int code = 0;
};

constexpr Sint16 TRIGGER_THRESHOLD = 16000;

ToggleBind toggleBind;
bool listening = false;
bool listenArmed = false;
bool wasDown = false;

std::string bindPath() {
    return Paths::GetUserDir().string() + "/frame_toggle_bind.txt";
}

void saveBind() {
    FILE* f = pc_fopen(bindPath().c_str(), "w");
    if (!f) return;
    fprintf(f, "%d %d\n", static_cast<int>(toggleBind.type), toggleBind.code);
    fclose(f);
}

template <typename Fn>
bool anyGamepad(Fn&& fn) {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    bool hit = false;
    if (ids) {
        for (int i = 0; i < count && !hit; i++) {
            SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
            hit = pad && fn(pad);
        }
        SDL_free(ids);
    }
    return hit;
}

bool isDown(const ToggleBind& bind) {
    switch (bind.type) {
        case BindType::Key: {
            int numKeys = 0;
            const bool* keys = SDL_GetKeyboardState(&numKeys);
            return keys && bind.code < numKeys && keys[bind.code];
        }
        case BindType::Button:
            return anyGamepad([&](SDL_Gamepad* pad) {
                return SDL_GetGamepadButton(pad, static_cast<SDL_GamepadButton>(bind.code));
            });
        case BindType::Trigger:
            return anyGamepad([&](SDL_Gamepad* pad) {
                return SDL_GetGamepadAxis(pad, static_cast<SDL_GamepadAxis>(bind.code)) > TRIGGER_THRESHOLD;
            });
        default:
            return false;
    }
}

ToggleBind findHeld() {
    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    for (int i = 0; keys && i < numKeys; i++) {
        if (keys[i]) return {BindType::Key, i};
    }
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; b++) {
        if (isDown({BindType::Button, b})) return {BindType::Button, b};
    }
    for (int a : {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER}) {
        if (isDown({BindType::Trigger, a})) return {BindType::Trigger, a};
    }
    return {};
}

const char* bindName(const ToggleBind& bind) {
    switch (bind.type) {
        case BindType::Key:
            return SDL_GetScancodeName(static_cast<SDL_Scancode>(bind.code));
        case BindType::Button:
            return SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(bind.code));
        case BindType::Trigger:
            return bind.code == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? "L2 / LT" : "R2 / RT";
        default:
            return "none";
    }
}

void toggleDeltaTime() {
    cr::vdt::setEnabled(!cr::vdt::isEnabled());
}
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
        ImGui::Text("Toggle DT 1 / tick rate: %s", listening ? "press a key/button..." : bindName(toggleBind));
        if (ImGui::SmallButton(listening ? "Cancel" : "Bind")) {
            listening = !listening;
            listenArmed = false;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear##togglebind")) {
            listening = false;
            toggleBind = {};
            saveBind();
        }

        ImGui::Separator();
        ImGui::Text("Effective DT:   %.5f%s", cr::vdt::get(), cr::vdt::isForcedVDT() ? " (forced)" : "");
        ImGui::Text("Sim rate:       %d", cr::vdt::getSimRate());
        ImGui::Text("FPS:            %.1f", cr::vdt::fps());
    }
    ImGui::End();
}

void pollHotkey(void) {
    if (listening) {
        const ToggleBind held = findHeld();
        if (!listenArmed) {
            listenArmed = held.type == BindType::None;
        } else if (held.type != BindType::None) {
            if (!(held.type == BindType::Key && held.code == SDL_SCANCODE_ESCAPE)) {
                toggleBind = held;
                saveBind();
            }
            listening = false;
            wasDown = true;
        }
        return;
    }

    const bool down = isDown(toggleBind);
    if (down && !wasDown) {
        toggleDeltaTime();
    }
    wasDown = down;
}

void loadFromDisk(void) {
    FILE* f = pc_fopen(bindPath().c_str(), "r");
    if (!f) return;
    int type = 0;
    int code = 0;
    if (fscanf(f, "%d %d", &type, &code) == 2 && type > 0 && type <= static_cast<int>(BindType::Trigger)) {
        toggleBind = {static_cast<BindType>(type), code};
    }
    fclose(f);
}

void drawMenuItem(void) {
    ImGui::MenuItem("Frame Control", nullptr, &showFrameControl);
}

}

#endif
