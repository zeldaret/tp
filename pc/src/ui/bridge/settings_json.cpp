#include "cr/ui/bridge/settings_json.hpp"

#include "cr/core/config/config.hpp"

#include <charconv>
#include <cstdlib>
#include <type_traits>
#include <variant>

namespace cr::ui::bridge {
    namespace {
        double shortest(float value) {
            char buffer[32];
            const auto [end, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (ec != std::errc())
                return value;
            *end = '\0';
            return std::strtod(buffer, nullptr);
        }
    } // namespace

    std::string bindingSettingId(int action, int slot) {
        return "rebind." + std::to_string(action) + "." + std::to_string(slot);
    }

    const char *bindingName(int action, int slot) {
        const char *name = InputConfig::getBindingDisplayName(Config::input.bindings[action][slot]);
        return name ? name : "";
    }

    Json settingToJson(const settings::Value &value) {
        return std::visit(
            [](const auto &v) -> Json {
                if constexpr (std::is_same_v<std::decay_t<decltype(v)>, float>)
                    return shortest(v);
                else
                    return v;
            },
            value);
    }
} // namespace cr::ui::bridge
