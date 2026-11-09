#include "cr/core/settings/settings.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/config/input/input_config.hpp"
#include "cr/core/config/qol_presets.hpp"
#include "cr/menu/menu_model.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <tuple>
#include <type_traits>
#include <utility>

namespace cr::settings {
    namespace {
        std::vector<std::pair<int, Listener> > sListeners;
        int sNextToken = 1;
        bool sDirty = false;

        template<typename T>
        constexpr Kind kindOf() {
            if constexpr (std::is_same_v<T, bool>) {
                return Kind::Bool;
            } else if constexpr (std::is_same_v<T, int>) {
                return Kind::Int;
            } else if constexpr (std::is_same_v<T, float>) {
                return Kind::Float;
            } else {
                static_assert(std::is_same_v<T, std::string>);
                return Kind::String;
            }
        }

        template<typename Section>
        void addSection(std::vector<Entry> &out, const char *category, Section &section) {
            std::apply([&](auto &... entry) {
                (out.push_back(Entry{
                    std::string(category) + "." + entry.key,
                    category,
                    kindOf<std::decay_t<decltype(entry.value)> >(),
                    &entry.value,
                }), ...);
            }, section.entries());
        }

        template<typename T>
        void addInput(std::vector<Entry> &out, const char *key, T &field) {
            out.push_back(Entry{std::string("input.") + key, "input", kindOf<T>(), &field});
        }

        const MenuOption *findOption(const std::vector<MenuItem> &items, const void *target) {
            for (const MenuItem &item: items) {
                if (const auto *option = std::get_if<MenuOption>(&item)) {
                    const void *pointer = option->boolPtr != nullptr ? static_cast<const void *>(option->boolPtr)
                                          : option->valuePtr != nullptr ? static_cast<const void *>(option->valuePtr)
                                          : static_cast<const void *>(option->fvaluePtr);
                    if (pointer == target)
                        return option;
                } else if (const auto *category = std::get_if<MenuCategory>(&item)) {
                    if (const MenuOption *found = findOption(category->contents, target))
                        return found;
                }
            }
            return nullptr;
        }

        const MenuOption *optionFor(const void *target) {
            return target != nullptr ? findOption(cr::menu::rootItems(), target) : nullptr;
        }

        void applyRange(Entry &entry) {
            const MenuOption *option = optionFor(entry.target);
            if (option == nullptr) {
                return;
            }
            if (option->type == OptionType::Slider) {
                entry.bounded = true;
                entry.minValue = option->sliderMin;
                entry.maxValue = option->sliderMax;
            } else if (option->type == OptionType::Cycle && !option->rawValues.empty()) {
                const auto [lowest, highest] = std::minmax_element(option->rawValues.begin(), option->rawValues.end());
                entry.bounded = true;
                entry.minValue = *lowest;
                entry.maxValue = *highest;
            }
        }

        std::vector<Entry> buildEntries() {
            std::vector<Entry> out;
            addSection(out, "display", Config::display);
            addSection(out, "enhancements", Config::enhancements);
            addSection(out, "game", Config::game);
            addSection(out, "audio", Config::audio);
            addSection(out, "cosmetics", Config::cosmetics);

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
            for (Entry &entry: out) {
                applyRange(entry);
            }
            return out;
        }

        float asFloat(const Value &value) {
            if (const bool *flag = std::get_if<bool>(&value)) {
                return *flag ? 1.0f : 0.0f;
            }
            if (const int *number = std::get_if<int>(&value)) {
                return static_cast<float>(*number);
            }
            if (const float *number = std::get_if<float>(&value)) {
                return *number;
            }
            return 0.0f;
        }

        void applyOption(const Entry &entry) {
            const MenuOption *option = optionFor(entry.target);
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

        bool parseInt(const std::string &text, int &out) {
            const char *end = text.data() + text.size();
            const auto [ptr, ec] = std::from_chars(text.data(), end, out);
            return ec == std::errc() && ptr == end;
        }

        bool parseFloat(const std::string &text, float &out) {
            char *end = nullptr;
            out = std::strtof(text.c_str(), &end);
            return !text.empty() && end == text.c_str() + text.size() && std::isfinite(out);
        }

        template<typename T>
        bool convert(const Value &value, T &out) {
            if constexpr (std::is_same_v<T, std::string>) {
                if (const std::string *s = std::get_if<std::string>(&value)) {
                    out = *s;
                    return true;
                }
                return false;
            } else {
                return std::visit([&](const auto &v) {
                    using V = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<V, std::string>) {
                        if constexpr (std::is_same_v<T, bool>) {
                            if (v == "true" || v == "1") {
                                out = true;
                                return true;
                            }
                            if (v == "false" || v == "0") {
                                out = false;
                                return true;
                            }
                            return false;
                        } else if constexpr (std::is_same_v<T, int>) {
                            return parseInt(v, out);
                        } else {
                            return parseFloat(v, out);
                        }
                    } else if constexpr (std::is_same_v<T, int> && std::is_same_v<V, float>) {
                        if (!std::isfinite(v)) {
                            return false;
                        }
                        const double clamped = std::clamp(static_cast<double>(v),
                                                          static_cast<double>(std::numeric_limits<int>::min()),
                                                          static_cast<double>(std::numeric_limits<int>::max()));
                        out = static_cast<int>(std::lround(clamped));
                        return true;
                    } else if constexpr (std::is_same_v<T, float> && std::is_same_v<V, float>) {
                        if (!std::isfinite(v)) {
                            return false;
                        }
                        out = v;
                        return true;
                    } else {
                        out = static_cast<T>(v);
                        return true;
                    }
                }, value);
            }
        }

        template<typename T>
        bool store(const Entry &entry, const Value &value) {
            T next{};
            if (!convert(value, next)) {
                return false;
            }
            if constexpr (std::is_same_v<T, int>) {
                if (entry.bounded) {
                    next = std::clamp(next, static_cast<int>(std::lround(entry.minValue)),
                                      static_cast<int>(std::lround(entry.maxValue)));
                }
            } else if constexpr (std::is_same_v<T, float>) {
                if (entry.bounded) {
                    next = std::clamp(next, entry.minValue, entry.maxValue);
                }
            }
            T &current = *static_cast<T *>(entry.target);
            if (current == next) {
                return false;
            }
            current = std::move(next);
            return true;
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
            if (entry.target == target) {
                return &entry;
            }
        }
        return nullptr;
    }

    Value get(const Entry &entry) {
        switch (entry.kind) {
            case Kind::Bool:
                return *static_cast<const bool *>(entry.target);
            case Kind::Int:
                return *static_cast<const int *>(entry.target);
            case Kind::Float:
                return *static_cast<const float *>(entry.target);
            case Kind::String:
                return *static_cast<const std::string *>(entry.target);
        }
        return false;
    }

    bool set(const Entry &entry, const Value &value) {
        bool changed = false;
        switch (entry.kind) {
            case Kind::Bool:
                changed = store<bool>(entry, value);
                break;
            case Kind::Int:
                changed = store<int>(entry, value);
                break;
            case Kind::Float:
                changed = store<float>(entry, value);
                break;
            case Kind::String:
                changed = store<std::string>(entry, value);
                break;
        }
        if (changed) {
            commit(entry.target);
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
        if (entry->target == &preset) {
            ApplyQolPreset(static_cast<QolPreset>(preset));
            notifyCategory(entry->category);
            return;
        }

        if (entry->category == "enhancements" && preset != static_cast<int>(QolPreset::Custom)) {
            preset = static_cast<int>(QolPreset::Custom);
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
