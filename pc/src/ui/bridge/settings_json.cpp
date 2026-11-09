#include "cr/ui/bridge/settings_json.hpp"

#include <charconv>
#include <type_traits>
#include <variant>

namespace cr::ui::bridge {
    namespace {
        double shortest(float value) {
            char buffer[32];
            const auto [end, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value);
            double result = value;
            if (ec == std::errc())
                std::from_chars(buffer, end, result);
            return result;
        }
    } // namespace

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
