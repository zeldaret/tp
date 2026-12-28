#include "cr/core/settings/settings.hpp"

#include "cr/core/settings/catalog.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/config/input/input_config.hpp"
#include "cr/core/config/qol_presets.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cr::settings {
    namespace {
        std::vector<std::pair<int, Listener> > sListeners;
        int sNextToken = 1;
        bool sDirty = false;

        template<typename Section>
        void addSection(std::vector<Entry> &out, Section &section) {
            std::apply([&](auto &... entry) {
                (out.push_back(Entry{std::string(section.header) + "." + entry.key, section.header, &entry.value}), ...);
            }, section.entries());
        }

        template<typename T>
        void addInput(std::vector<Entry> &out, const char *key, T &field) {
            out.push_back(Entry{std::string(Config::input.header) + "." + key, Config::input.header, &field});
        }

        std::vector<Entry> buildEntries() {
            std::vector<Entry> out;
            addSection(out, Config::display);
            addSection(out, Config::enhancements);
            addSection(out, Config::game);
            addSection(out, Config::audio);
            addSection(out, Config::cosmetics);
            addSection(out, Config::freecam);

            InputConfig &in = Config::input;
            addInput(out, "deadzone_left", in.deadzone_left);
            addInput(out, "deadzone_right", in.deadzone_right);
            addInput(out, "mouse_sensitivity", in.mouse_sensitivity);
            addInput(out, "mouse_mode", in.mouse_mode);
            addInput(out, "gyro_enabled", in.gyro_enabled);
            addInput(out, "gyro_sensitivity", in.gyro_sensitivity);
            addInput(out, "gyro_invert_x", in.gyro_invert_x);
            addInput(out, "gyro_invert_y", in.gyro_invert_y);
            addInput(out, "background_input", in.background_input);
            addInput(out, "invert_x", in.invert_x);
            addInput(out, "invert_y", in.invert_y);
            addInput(out, "invert_x_camera", in.invert_x_camera);
            addInput(out, "invert_y_camera", in.invert_y_camera);
            addInput(out, "invert_x_aiming", in.invert_x_aiming);
            addInput(out, "invert_y_aiming", in.invert_y_aiming);
            return out;
        }

        const MenuOption *findOption(const std::vector<MenuItem> &items, const void *target) {
            for (const MenuItem &item: items) {
                if (const auto *option = std::get_if<MenuOption>(&item)) {
                    if (option->valueAddress() == target)
                        return option;
                } else if (const auto *category = std::get_if<MenuCategory>(&item)) {
                    if (const MenuOption *found = findOption(category->contents, target))
                        return found;
                }
            }
            return nullptr;
        }

        const MenuOption *optionFor(const void *target) {
            return target != nullptr ? findOption(rootItems(), target) : nullptr;
        }

        std::optional<double> numeric(const Value &value) {
            if (const bool *flag = std::get_if<bool>(&value)) {
                return *flag ? 1.0 : 0.0;
            }
            if (const int *number = std::get_if<int>(&value)) {
                return static_cast<double>(*number);
            }
            if (const float *number = std::get_if<float>(&value)) {
                return std::isfinite(*number) ? std::optional<double>(*number) : std::nullopt;
            }
            return std::nullopt;
        }

        double constrain(const MenuOption *option, double value) {
            if (option == nullptr) {
                return value;
            }
            if (option->type == OptionType::Slider) {
                return std::clamp(value, static_cast<double>(option->sliderMin), static_cast<double>(option->sliderMax));
            }
            if (option->type == OptionType::Cycle && !option->rawValues.empty()) {
                const auto nearest = std::min_element(option->rawValues.begin(), option->rawValues.end(),
                                                      [value](float left, float right) {
                                                          return std::fabs(left - value) < std::fabs(right - value);
                                                      });
                return *nearest;
            }
            return value;
        }

        template<typename T>
        bool assign(T &current, T next) {
            if (current == next) {
                return false;
            }
            current = std::move(next);
            return true;
        }

        bool store(const Entry &entry, const Value &value) {
            return std::visit([&](auto *current) -> bool {
                using T = std::remove_pointer_t<decltype(current)>;
                if constexpr (std::is_same_v<T, std::string>) {
                    const std::string *text = std::get_if<std::string>(&value);
                    return text != nullptr && assign(*current, *text);
                } else {
                    const std::optional<double> number = numeric(value);
                    if (!number) {
                        return false;
                    }
                    const double constrained = constrain(optionFor(current), *number);
                    if constexpr (std::is_same_v<T, bool>) {
                        return assign(*current, constrained != 0.0);
                    } else if constexpr (std::is_same_v<T, int>) {
                        const double clamped = std::clamp(constrained,
                                                          static_cast<double>(std::numeric_limits<int>::min()),
                                                          static_cast<double>(std::numeric_limits<int>::max()));
                        return assign(*current, static_cast<int>(std::lround(clamped)));
                    } else {
                        return assign(*current, static_cast<float>(constrained));
                    }
                }
            }, entry.target);
        }

        float asFloat(const Value &value) {
            return static_cast<float>(numeric(value).value_or(0.0));
        }

        void applyOption(const Entry &entry) {
            const MenuOption *option = optionFor(entry.address());
            if (option != nullptr && option->onChange != nullptr) {
                option->onChange(asFloat(get(entry)));
            }
        }

        void deliver(const std::vector<std::pair<int, Listener> > &listeners, const Entry &entry) {
            for (const auto &[token, listener]: listeners) {
                listener(entry);
            }
        }

        void notify(const Entry &entry) {
            deliver(std::vector(sListeners), entry);
        }

        void notifyCategory(std::string_view category) {
            const std::vector listeners(sListeners);
            for (const Entry &entry: entries()) {
                if (entry.category == category) {
                    deliver(listeners, entry);
                }
            }
        }
    }

    const std::vector<Entry> &entries() {
        static const std::vector<Entry> sEntries = buildEntries();
        return sEntries;
    }

    const Entry *find(std::string_view id) {
        for (const Entry &entry: entries()) {
            if (entry.id == id) {
                return &entry;
            }
        }
        return nullptr;
    }

    const Entry *findByTarget(const void *target) {
        for (const Entry &entry: entries()) {
            if (entry.address() == target) {
                return &entry;
            }
        }
        return nullptr;
    }

    Value get(const Entry &entry) {
        return std::visit([](auto *current) -> Value { return *current; }, entry.target);
    }

    bool set(const Entry &entry, const Value &value) {
        const bool changed = store(entry, value);
        if (changed) {
            commit(entry.address());
        }
        return changed;
    }

    void commit(const void *target) {
        const Entry *entry = findByTarget(target);
        if (entry == nullptr) {
            return;
        }

        sDirty = true;
        applyOption(*entry);

        int &preset = Config::enhancements.qol_preset.value;
        if (entry->address() == &preset) {
            config::applyQolPreset(static_cast<config::QolPreset>(preset));
            notifyCategory(entry->category);
            return;
        }

        if (entry->category == Config::enhancements.header && config::belongsToQolPreset(entry->address())
            && preset != static_cast<int>(config::QolPreset::Custom)) {
            preset = static_cast<int>(config::QolPreset::Custom);
            if (const Entry *presetEntry = findByTarget(&preset)) {
                notify(*presetEntry);
            }
        }

        notify(*entry);
    }

    int subscribe(Listener listener) {
        const int token = sNextToken++;
        sListeners.emplace_back(token, std::move(listener));
        return token;
    }

    void unsubscribe(int token) {
        std::erase_if(sListeners, [token](const auto &pair) { return pair.first == token; });
    }

    void save() {
        if (!sDirty) {
            return;
        }
        sDirty = false;
        Config::WriteConfig();
    }
}
