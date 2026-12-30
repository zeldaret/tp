#include "cr/core/config/input/input_config.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/input/platform.hpp"
#include "rainfall/input/local_source.hpp"
#include "rainfall/input/rumble.h"

#include <rainfall/input/backend/input_backend.h>
#ifndef __SWITCH__
#include <SDL3/SDL_hints.h>
#endif

#include <cstdio>

static const char* sActionNames[] = {
    "A Button", "B Button", "X Button", "Y Button",
    "L Trigger", "R Trigger", "Z Button", "Start",
    "D-Pad Up", "D-Pad Down", "D-Pad Left", "D-Pad Right",
    "Stick Up", "Stick Down", "Stick Left", "Stick Right",
    "C-Stick Up", "C-Stick Down", "C-Stick Left", "C-Stick Right",
    "Slow Modifier","Turbo Modifier","Rewind",
};

static const char* sActionKeys[] = {
    "a", "b", "x", "y", "l", "r", "z", "start",
    "dup", "ddown", "dleft", "dright",
    "sup", "sdown", "sleft", "sright",
    "cup", "cdown", "cleft", "cright",
    "mslow","mturbo","rewind",
};

static const int sActionTableCount = (int)(sizeof(sActionNames) / sizeof(sActionNames[0]));

static bool bindingsEqual(rainfall::input::Binding a, rainfall::input::Binding b) {
    return a.type == b.type && a.code == b.code && a.type != rainfall::input::SourceType::None;
}

static rainfall::input::Binding readBinding(inih::INIReader& r, const char* header, int action, int slot) {
    char key[32];
    snprintf(key, sizeof(key), "%s_%d", sActionKeys[action], slot);
    std::string val = r.Get<std::string>(header, key, std::string("none"));
    rainfall::input::Binding parsed;
    return rainfall::input::parseBinding(val.c_str(), &parsed) ? parsed : rainfall::input::bindingNone();
}

#ifdef __SWITCH__
static bool hasControllerInKeyboardSlot(inih::INIReader& r, const char* header) {
    for (int a = 0; a < GC_ACTION_COUNT; a++) {
        if (a != GC_L && readBinding(r, header, a, 0).type != rainfall::input::SourceType::None)
            return true;
    }
    return false;
}

static void loadKeyboardSlotLayout(InputConfig& config, inih::INIReader& r) {
    for (int a = 0; a < GC_ACTION_COUNT; a++) {
        rainfall::input::Binding original = readBinding(r, config.header, a, 0);
        if (original.type != rainfall::input::SourceType::None)
            config.setBinding(a, 1, original);
    }

    rainfall::input::Binding reboundL = readBinding(r, config.header, GC_L, 1);
    if (reboundL.type != rainfall::input::SourceType::None && !bindingsEqual(reboundL, config.bindings[GC_L][0])) {
        config.setBinding(GC_L, 0, config.bindings[GC_L][1]);
        config.setBinding(GC_L, 1, reboundL);
    }

    for (int a = 0; a < GC_ACTION_COUNT; a++) {
        rainfall::input::Binding rebound = readBinding(r, config.header, a, 1);
        if (a == GC_L || rebound.type == rainfall::input::SourceType::None) continue;

        if (config.bindings[a][1].type == rainfall::input::SourceType::None)
            config.setBinding(a, 1, rebound);
        else
            config.applyRebind(a, 1, rebound);
    }
}
#endif

void InputConfig::parseSection(inih::INIReader& r) {
    resetDefaults();
    deadzone_left      = r.Get<float>(header, "deadzone_left",     std::move(float(deadzone_left)));
    deadzone_right     = r.Get<float>(header, "deadzone_right",    std::move(float(deadzone_right)));
    mouse_sensitivity  = r.Get<float>(header, "mouse_sensitivity", std::move(float(mouse_sensitivity)));
    background_input   = r.Get<bool> (header, "background_input",  std::move(bool(background_input)));
    rumble             = r.Get<bool> (header, "rumble",            std::move(bool(rumble)));
    virtual_notches    = r.Get<bool> (header, "virtual_notches",   std::move(bool(virtual_notches)));
    virtual_notch_intensity = r.Get<float>(header, "virtual_notch_intensity", std::move(float(virtual_notch_intensity)));

    gyro_enabled       = r.Get<bool> (header, "gyro_enabled",      std::move(bool(gyro_enabled)));
    //gyro_use_mouse     = r.Get<bool> (header, "gyro_use_mouse",    std::move(bool(gyro_use_mouse)));
    gyro_sensitivity   = r.Get<float>(header, "gyro_sensitivity",  std::move(float(gyro_sensitivity)));
    gyro_invert_x      = r.Get<bool> (header, "gyro_invert_x",     std::move(bool(gyro_invert_x)));
    gyro_invert_y      = r.Get<bool> (header, "gyro_invert_y",     std::move(bool(gyro_invert_y)));
    //gyro_roll_mode     = r.Get<bool> (header, "gyro_roll_mode",    std::move(bool(gyro_roll_mode)));

    invert_x           = r.Get<bool>(header, "invert_x",           std::move(bool(invert_x)));
    invert_y           = r.Get<bool>(header, "invert_y",           std::move(bool(invert_y)));

    invert_x_camera    = r.Get<bool>(header, "invert_x_camera",    std::move(bool(invert_x_camera)));
    invert_y_camera    = r.Get<bool>(header, "invert_y_camera",    std::move(bool(invert_y_camera)));
    invert_x_aiming    = r.Get<bool>(header, "invert_x_aiming",    std::move(bool(invert_x_aiming)));
    invert_y_aiming    = r.Get<bool>(header, "invert_y_aiming",    std::move(bool(invert_y_aiming)));

#ifdef __SWITCH__
    if (hasControllerInKeyboardSlot(r, header)) {
        loadKeyboardSlotLayout(*this, r);
        return;
    }
#endif

    for (int a = 0; a < GC_ACTION_COUNT && a < sActionTableCount; a++) {
        for (int s = 0; s < 2; s++) {
            rainfall::input::Binding parsed = readBinding(r, header, a, s);
            if (parsed.type != rainfall::input::SourceType::None)
                bindings[a][s] = parsed;
        }
    }
}

void InputConfig::writeSection(inih::INIReader& r) {
    r.InsertEntry(header, "background_input",  background_input);
    r.InsertEntry(header, "rumble",            rumble);
    r.InsertEntry(header, "virtual_notches",   virtual_notches);
    r.InsertEntry(header, "virtual_notch_intensity", virtual_notch_intensity);
    r.InsertEntry(header, "deadzone_left",     deadzone_left);
    r.InsertEntry(header, "deadzone_right",    deadzone_right);
    r.InsertEntry(header, "mouse_sensitivity", mouse_sensitivity);

    r.InsertEntry(header, "invert_x",          invert_x);
    r.InsertEntry(header, "invert_y",          invert_y);

    r.InsertEntry(header, "invert_x_camera",   invert_x_camera);
    r.InsertEntry(header, "invert_y_camera",   invert_y_camera);
    r.InsertEntry(header, "invert_x_aiming",   invert_x_aiming);
    r.InsertEntry(header, "invert_y_aiming",   invert_y_aiming);

    r.InsertEntry(header, "gyro_enabled",      gyro_enabled);
    //r.InsertEntry(header, "gyro_use_mouse",    gyro_use_mouse);
    r.InsertEntry(header, "gyro_sensitivity",  gyro_sensitivity);
    r.InsertEntry(header, "gyro_invert_x",     gyro_invert_x);
    r.InsertEntry(header, "gyro_invert_y",     gyro_invert_y);
    //r.InsertEntry(header, "gyro_roll_mode",    gyro_roll_mode);

    for (int a = 0; a < GC_ACTION_COUNT && a < sActionTableCount; a++) {
        for (int s = 0; s < 2; s++) {
            char key[32], val[32];
            snprintf(key, sizeof(key), "%s_%d", sActionKeys[a], s);
            rainfall::input::formatBinding(bindings[a][s], val, sizeof(val));
            r.InsertEntry(header, std::string(key), std::string(val));
        }
    }
}

void InputConfig::resetDefaults() {
    background_input = false;
    rumble = true;
    virtual_notches = false;
    virtual_notch_intensity = 1.0f;
    cr::input::platform::resetDefaults(bindings);
}

void InputConfig::registerWithRainfall() const {
#ifndef __SWITCH__
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, background_input ? "1" : "0");
#endif

    pcRumbleSetStrength(rumble ? 1.0f : 0.0f);

    for (int ch = 0; ch < rainfall::input::kMaxGamepads; ch++) {
        rainfall::pad::LocalSource* src = rainfall::pad::getLocalSource(ch);
        if (!src) continue;

        src->SetBindings(const_cast<rainfall::input::Binding*>(&bindings[0][0]), GC_ACTION_COUNT);
        src->SetDeadzones(deadzone_left, deadzone_right);
        src->SetMouseSensitivity(mouse_sensitivity);
        src->SetVirtualNotches(virtual_notches);
        src->SetVirtualNotchIntensity(virtual_notch_intensity);
        src->SetMainStickInvert(invert_x, invert_y);
        src->SetCStickInvert(invert_x_camera, invert_y_camera);
    }
}

const char* InputConfig::getActionName(int action) {
    if (action < 0 || action >= GC_ACTION_COUNT || action >= sActionTableCount) return "???";
    return sActionNames[action] ? sActionNames[action] : "???";
}

const char* InputConfig::getBindingDisplayName(rainfall::input::Binding binding) {
    return cr::input::platform::getDisplayName(binding);
}

bool InputConfig::isListenCandidate(int scancode) {
    return cr::input::platform::isListenCandidate(scancode);
}

void InputConfig::setBinding(int action, int slot, rainfall::input::Binding binding) {
    if (action < 0 || action >= GC_ACTION_COUNT || slot < 0 || slot > 1) return;
    bindings[action][slot] = binding;
}

void InputConfig::clearBinding(int action, int slot) {
    if (action < 0 || action >= GC_ACTION_COUNT || slot < 0 || slot > 1) return;
    bindings[action][slot] = rainfall::input::bindingNone();
}

int InputConfig::gamepadButtonFor(int action, int fallback) const {
    for (int slot = 1; slot >= 0; slot--) {
        if (bindings[action][slot].type == rainfall::input::SourceType::GamepadButton)
            return bindings[action][slot].code;
    }
    return fallback;
}

void InputConfig::applyRebind(int action, int slot, rainfall::input::Binding binding) {
    rainfall::input::Binding displaced = bindings[action][slot];
    for (int a = 0; a < GC_ACTION_COUNT; a++) {
        for (int s = 0; s < 2; s++) {
            if (a == action && s == slot) continue;
            if (bindingsEqual(bindings[a][s], binding)) {
                bindings[a][s] = displaced;
                break;
            }
        }
    }
    setBinding(action, slot, binding);
    registerWithRainfall();
}
