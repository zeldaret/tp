#include "cr/core/settings/settings.hpp"

#include "cr/audio/volume.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/config/input/input_config.hpp"
#include "cr/core/config/qol_presets.hpp"
#include "cr/core/service_locator.hpp"

#include "Z2AudioLib/Z2AudioMgr.h"

#include <rainfall/input/backend/input_backend.h>
#include <rainfall/render/rf/renderer.h>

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
        struct Effect {
            const void *target;

            void (*apply)();
        };

        struct Range {
            const void *target;
            float min;
            float max;
        };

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

        const Range kRanges[] = {
            {&Config::game.language.value, -1.0f, 4.0f}, // 4 because there is no dutch
            {&Config::game.creact_mode.value, 0.0f, 2.0f},
            {&Config::game.creact_ui_scale.value, 0.5f, 2.0f},
            {&Config::game.ui_form_factor.value, 0.0f, 2.0f},
            {&Config::display.fps_limit.value, 0.0f, 240.0f},
            {&Config::display.window_mode.value, 0.0f, 2.0f},
            {&Config::display.display_mode.value, 0.0f, 2.0f},
            {&Config::display.render_scale.value, 1.0f, 6.0f},
            {&Config::enhancements.qol_preset.value, 0.0f, 3.0f},
            {&Config::enhancements.bloom.value, 0.0f, 200.0f},
            {&Config::enhancements.dof.value, -255.0f, -180.0f},
            {&Config::enhancements.water_tex.value, 0.0f, 2.0f},
            {&Config::enhancements.fps_counter_scale.value, 0.5f, 2.0f},
            {&Config::enhancements.climb_speed.value, 0.5f, 5.0f},
            {&Config::enhancements.iron_boots_speed.value, 0.1f, 1.5f},
            {&Config::enhancements.hookshot_vines.value, 0.0f, 1.0f},
            {&Config::enhancements.spinner_speed.value, 0.1f, 5.0f},
            {&Config::enhancements.damage_taken_multiplier.value, 0.0f, 3.0f},
            {&Config::enhancements.damage_dealt_multiplier.value, 0.0f, 3.0f},
            {&Config::enhancements.wolf_sense_intensity.value, 0.0f, 100.0f},
            {&Config::enhancements.tears_collect_speed.value, 0.0f, 5.0f},
            {&Config::enhancements.analog_cam_sensitivity_x.value, 0.1f, 5.0f},
            {&Config::enhancements.analog_cam_sensitivity_y.value, 0.1f, 5.0f},
            {&Config::enhancements.first_person_sensitivity.value, 0.1f, 5.0f},
            {&Config::audio.music_vol.value, 0.0f, 100.0f},
            {&Config::audio.sfx_vol.value, 0.0f, 100.0f},
            {&Config::audio.audio_mode.value, 0.0f, 1.0f},
            {&Config::audio.reverb.value, 0.0f, 1.0f},
            {&Config::input.deadzone_left, 0.05f, 1.0f},
            {&Config::input.deadzone_right, 0.05f, 1.0f},
            {&Config::input.mouse_sensitivity, 0.1f, 1.0f},
            {&Config::input.gyro_sensitivity, 1.0f, 25.0f},
        };

        void applyRange(Entry &entry) {
            for (const Range &range: kRanges) {
                if (range.target == entry.target) {
                    entry.bounded = true;
                    entry.minValue = range.min;
                    entry.maxValue = range.max;
                    return;
                }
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

        void applyVSync() {
            rfRendererSetVSync(Config::display.vsync.value);
        }

        void applyWindowMode() {
            rfRendererSetWindowMode(Config::display.window_mode.value);
        }

        void applyRenderScale() {
            const float scale = Config::display.render_scale.value;
            cr::platform::IPlatform *platform = cr::core::service_locator::GetPlatform();
            rfRendererSetRenderScale(platform != nullptr ? platform->ClampRenderScale(scale) : scale);
        }

        void applyVolume() {
            cr::audio::applyConfig();
        }

        void applyAudioMode() {
            Z2AudioMgr *mgr = Z2GetAudioMgr();
            if (mgr == nullptr) {
                return;
            }
            mgr->setOutputMode(Config::audio.audio_mode.value == 0 ? 1 : 0);
        }

        void applyMouseMode() {
            rfInputSetMouseModeEnabled(Config::input.mouse_mode);
            Config::input.registerWithRainfall();
        }

        void applyInputConfig() {
            Config::input.registerWithRainfall();
        }

        const Effect kEffects[] = {
            {&Config::display.vsync.value, applyVSync},
            {&Config::display.window_mode.value, applyWindowMode},
            {&Config::display.render_scale.value, applyRenderScale},
            {&Config::audio.music_vol.value, applyVolume},
            {&Config::audio.sfx_vol.value, applyVolume},
            {&Config::audio.audio_mode.value, applyAudioMode},
            {&Config::input.mouse_mode, applyMouseMode},
        };

        void applyEffects(const Entry &entry) {
            for (const Effect &effect: kEffects) {
                if (effect.target == entry.target) {
                    effect.apply();
                    return;
                }
            }
            if (entry.category == "input") {
                applyInputConfig();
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
        applyEffects(*entry);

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
