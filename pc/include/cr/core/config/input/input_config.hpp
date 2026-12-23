#pragma once

#ifndef PC_INPUT_CONFIG_H
#define PC_INPUT_CONFIG_H

#include <rainfall/input/input.h>
#include <rainfall/input/hooks.h>
#include <rainfall/config/ini.h>

struct InputConfig {
    const char* header = "input";

    rainfall::input::Binding bindings[GC_ACTION_COUNT][2];
    float deadzone_left      = 0.1f;
    float deadzone_right     = 0.1f;
    float mouse_sensitivity  = 0.1f;
    bool  mouse_mode         = false;
    bool  gyro_enabled       = false;
    float gyro_sensitivity   = 25.0f;
    bool  gyro_invert_x      = false;
    bool  gyro_invert_y      = false;
    bool  background_input   = false;
    bool  virtual_notches    = false;
    float virtual_notch_intensity = 1.0f;

    bool  invert_x           = false;
    bool  invert_y           = false;

    bool  invert_x_camera    = false;
    bool  invert_y_camera    = false;
    bool  invert_x_aiming    = false;
    bool  invert_y_aiming    = false;

    void resetDefaults();
    void registerWithRainfall() const;
    
    void setBinding(int action, int slot, rainfall::input::Binding binding);
    void clearBinding(int action, int slot);
    void applyRebind(int action, int slot, rainfall::input::Binding binding);

    int gamepadButtonFor(int action, int fallback) const;

    void parseSection(inih::INIReader& r);
    void writeSection(inih::INIReader& r);
    static bool isListenCandidate(int scancode);
    static const char* getBindingDisplayName(rainfall::input::Binding binding);
    static const char* getActionName(int action);
};

#endif
