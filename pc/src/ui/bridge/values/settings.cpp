#include "cr/menu/menu_model.hpp"
#include "cr/ui/bridge/module.hpp"
#include "cr/ui/bridge/settings_json.hpp"

#include <optional>

namespace cr::ui::bridge {
    namespace {
        const char *unitText(OptionUnit unit) {
            switch (unit) {
                case OptionUnit::Percent:
                    return "%";
                case OptionUnit::Times:
                    return "x";
                case OptionUnit::None:
                    return "";
            }
            return "";
        }

        const void *targetOf(const MenuOption &option) {
            if (option.boolPtr != nullptr)
                return option.boolPtr;
            if (option.valuePtr != nullptr)
                return option.valuePtr;
            return option.fvaluePtr;
        }

        std::optional<Json> optionJson(const MenuOption &option) {
            if (option.target == MenuTarget::Native)
                return std::nullopt;

            const settings::Entry *entry = settings::findByTarget(targetOf(option));
            if (entry == nullptr)
                return std::nullopt;

            Json item = {
                {"id", entry->id},
                {"label", option.label},
                {"description", option.description},
                {"note", option.note},
            };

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
                    item["unit"] = unitText(option.unit);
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
                for (const MenuItem &item: cr::menu::rootItems()) {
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
                return result;
            }
        };

        CR_BRIDGE_MODULE(SettingValues)
    } // namespace
} // namespace cr::ui::bridge
