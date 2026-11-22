#ifndef CR_UI_BRIDGE_SETTINGS_JSON_HPP
#define CR_UI_BRIDGE_SETTINGS_JSON_HPP

#include "cr/core/settings/settings.hpp"
#include "cr/ui/bridge/json.hpp"

namespace cr::ui::bridge {
    Json settingToJson(const settings::Value &value);
} // namespace cr::ui::bridge

#endif
