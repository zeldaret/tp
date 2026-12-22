#ifndef CR_UI_BRIDGE_SETTINGS_JSON_HPP
#define CR_UI_BRIDGE_SETTINGS_JSON_HPP

#include "cr/core/settings/settings.hpp"
#include "cr/ui/bridge/json.hpp"

#include <string>

namespace cr::ui::bridge {
    Json settingToJson(const settings::Value &value);

    std::string bindingSettingId(int action, int slot);

    const char *bindingName(int action, int slot);
} // namespace cr::ui::bridge

#endif
