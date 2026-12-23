#include "cr/core/config/config.hpp"
#include "cr/core/settings/catalog.hpp"
#include "cr/ui/bridge/module.hpp"
#include "cr/ui/bridge/settings_json.hpp"

#include <optional>

namespace cr::ui::bridge {
    namespace {
        std::optional<Json> optionJson(const MenuOption &option) {
            if (option.target == MenuTarget::Native)
                return std::nullopt;

            if (option.type == OptionType::Rebind) {
                const bool keyboard = option.rebindSource == RebindSource::Keyboard;
                return Json{
                    {"kind", "rebind"},
                    {"id", bindingSettingId(option.rebindAction, option.rebindSlot)},
                    {"label", option.label},
                    {"description", keyboard ? "Press Confirm, then the new key" : "Press Confirm, then the new button"},
                    {"action", option.rebindAction},
                    {"slot", option.rebindSlot},
                    {"source", keyboard ? "keyboard" : "gamepad"},
                };
            }

            const settings::Entry *entry = settings::findByTarget(option.valueAddress());
            if (entry == nullptr)
                return std::nullopt;

            Json item = {
                {"id", entry->id},
                {"label", option.label},
                {"description", option.description},
                {"note", option.note},
            };

            if (option.preview)
                item["preview"] = true;
            if (option.confirmOnChange)
                item["confirm"] = true;

            switch (option.type) {
                case OptionType::Toggle:
                    item["kind"] = "toggle";
                    return item;
                case OptionType::Cycle: {
                    Json options = Json::array();
                    for (size_t index = 0; index < option.choices.size(); index++) {
                        const float value = index < option.rawValues.size() ? option.rawValues[index] : static_cast<float>(index);
                        options.push_back({{"value", settingToJson(value)}, {"label", option.choices[index]}});
                    }
                    item["kind"] = "select";
                    item["options"] = options;
                    return item;
                }
                case OptionType::Slider:
                    item["kind"] = "slider";
                    item["min"] = settingToJson(option.sliderMin);
                    item["max"] = settingToJson(option.sliderMax);
                    item["step"] = settingToJson(option.sliderStep);
                    item["unit"] = option.unitSuffix();
                    return item;
                default:
                    return std::nullopt;
            }
        }

        void appendItems(const std::vector<MenuItem> &items, Json &out) {
            for (const MenuItem &item: items) {
                if (const auto *option = std::get_if<MenuOption>(&item)) {
                    if (std::optional<Json> json = optionJson(*option))
                        out.push_back(*json);
                } else if (const auto *category = std::get_if<MenuCategory>(&item)) {
                    if (category->target == MenuTarget::Native)
                        continue;

                    Json section = Json::array();
                    appendItems(category->contents, section);
                    if (section.empty())
                        continue;

                    out.push_back({{"kind", "header"}, {"label", category->label}});
                    for (Json &entry: section)
                        out.push_back(std::move(entry));
                }
            }
        }

        class SettingValues final : public Module {
        public:
            SettingValues() {
                answer("settings/schema", &SettingValues::schema);
                answer("settings/values", &SettingValues::values);
            }

        private:
            static Json schema(const Json &) {
                Json categories = Json::array();
                for (const MenuItem &item: settings::rootItems()) {
                    const auto *category = std::get_if<MenuCategory>(&item);
                    if (category == nullptr || category->target == MenuTarget::Native)
                        continue;

                    Json items = Json::array();
                    appendItems(category->contents, items);
                    if (items.empty())
                        continue;

                    categories.push_back({
                        {"label", category->label},
                        {"description", category->description},
                        {"items", items},
                    });
                }
                return categories;
            }

            static Json values(const Json &) {
                Json result = Json::object();
                for (const settings::Entry &entry: settings::entries())
                    result[entry.id] = settingToJson(settings::get(entry));
                for (int action = 0; action < GC_ACTION_COUNT; action++) {
                    for (int slot = 0; slot < 2; slot++)
                        result[bindingSettingId(action, slot)] = bindingName(action, slot);
                }
                return result;
            }
        };

        CR_BRIDGE_MODULE(SettingValues)
    } // namespace
} // namespace cr::ui::bridge
