#include "cr/menu/menu_model.hpp"

#include "cr/core/config/config.hpp"

#include <rainfall/render/rf/renderer.h>

namespace cr::menu {

namespace {

std::vector<MenuItem> rebindOptions(RebindSource source) {
    const int slot = source == RebindSource::Keyboard ? 0 : 1;

    std::vector<MenuItem> options;
    for (int action = 0; action < GC_ACTION_COUNT; action++) {
        options.push_back(MenuOption{{
            .label = InputConfig::getActionName(action),
            .type = OptionType::Rebind,
            .rebindSource = source,
            .rebindAction = action,
            .rebindSlot = slot,
        }});
    }
    return options;
}

}  // namespace

const std::vector<MenuItem>& rootItems() {
    static const std::vector<MenuItem> kRootItems = {
        MenuCategory{"Graphics", {
            MenuOption{{.label = "VSync Enabled",
                        .boolPtr = &Config::display.vsync.value,
                        .onChange = [](float) { rfRendererSetVSync(Config::display.vsync.value); }}},
        }},

        MenuCategory{"Input", {
            MenuCategory{"Keyboard", rebindOptions(RebindSource::Keyboard)},

            MenuCategory{"Sticks", {
                MenuOption{{.label = "Left Stick Deadzone",
                            .type = OptionType::Slider,
                            .sliderMin = 0.05f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.01f,
                            .fvaluePtr = &Config::input.deadzone_left,
                            .onChange = [](float) { Config::input.registerWithRainfall(); }}},
                MenuOption{{.label = "Right Stick Deadzone",
                            .type = OptionType::Slider,
                            .sliderMin = 0.05f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.01f,
                            .fvaluePtr = &Config::input.deadzone_right,
                            .onChange = [](float) { Config::input.registerWithRainfall(); }}},
            }},

            MenuCategory{"Controller", rebindOptions(RebindSource::Gamepad)},

            MenuCategory{"Mouse", {
                MenuOption{{.label = "Mouse Input Enabled",
                            .boolPtr = &Config::input.mouse_mode,
                            .onChange = [](float) { Config::input.registerWithRainfall(); }}},
                MenuOption{{.label = "Mouse Sensitivity",
                            .type = OptionType::Slider,
                            .sliderMin = 0.1f,
                            .sliderMax = 1.0f,
                            .sliderStep = 0.05f,
                            .fvaluePtr = &Config::input.mouse_sensitivity,
                            .onChange = [](float) { Config::input.registerWithRainfall(); }}},
            }},
        }},
    };
    return kRootItems;
}

}  // namespace cr::menu
