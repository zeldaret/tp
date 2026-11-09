#pragma once

#ifndef D_MENU_SETTINGS_DATA_H
#define D_MENU_SETTINGS_DATA_H

#include <dolphin/types.h>
#include <vector>
#include <cassert>
#include <variant>
#include <string>
#include <cmath>

enum class OptionType : u8 {
    Toggle,
    Cycle,
    Slider,
    Action,
    Rebind
};

enum class OptionUnit : u8 {
    None,
    Percent,
    Times,
};

enum class MenuTarget : u8 {
    Both,
    Native,
    Creact,
};

enum class RebindSource : u8 {
    Any,
    Keyboard,
    Gamepad,
};

struct MenuOption {
    const char* label = "";
    const char* description = "";
    const char* note = "";
    OptionType  type  = OptionType::Toggle;

    std::vector<const char*> choices;
    std::vector<float>         rawValues;

    float sliderMin  = 0.0f;
    float sliderMax  = 100.0f;
    float sliderStep = 1.0f;

    int*   valuePtr  = nullptr;
    float* fvaluePtr = nullptr;
    bool*  boolPtr  = nullptr;

    OptionUnit unit = OptionUnit::None;

    bool confirmOnChange = false;
    MenuTarget target = MenuTarget::Both;

    int rebindAction = -1;
    int rebindSlot   = 0;
    RebindSource rebindSource = RebindSource::Any;

    void (*onChange)(float newVal) = nullptr;
    int  (*validate)(float rawVal) = nullptr;
    bool (*visible)()              = nullptr;

    std::string actionText = "";

    [[nodiscard]] float cycleAdvance(int dir) const {
        assert(type == OptionType::Cycle);
        const int count = static_cast<int>(choices.size());

        int idx = 0;
        if (fvaluePtr && !rawValues.empty()) {
            float best = std::fabs(rawValues[0] - *fvaluePtr);
            for (int i = 1; i < count; ++i) {
                float d = std::fabs(rawValues[i] - *fvaluePtr);
                if (d < best) { best = d; idx = i; }
            }
        } else if (valuePtr) {
            for (int i = 0; i < count; ++i) {
                if ((int)rawValues[i] == *valuePtr) { idx = i; break; }
            }
        }

        idx = (idx + dir + count) % count;
        const float newRaw = rawValues.empty() ? static_cast<float>(idx) : rawValues[idx];
        if (fvaluePtr) *fvaluePtr = newRaw;
        else if (valuePtr) *valuePtr = static_cast<int>(newRaw);
        return newRaw;
    }

    [[nodiscard]] float sliderAdvance(int dir) const {
        assert(type == OptionType::Slider);
        assert(valuePtr != nullptr || fvaluePtr != nullptr);

        float cur = fvaluePtr ? *fvaluePtr : static_cast<float>(*valuePtr);
        float v = cur + static_cast<float>(dir) * sliderStep;

        if (validate) {
            v = static_cast<float>(validate(v));
        } else {
            if (sliderStep > 0.0f) {
                const float steps = std::round((v - sliderMin) / sliderStep);
                v = sliderMin + steps * sliderStep;
            }
            if (v < sliderMin) v = sliderMin;
            if (v > sliderMax) v = sliderMax;
        }

        if (fvaluePtr) *fvaluePtr = v;
        else           *valuePtr  = static_cast<int>(std::lround(v));

        return v;
    }

    [[nodiscard]] int cycleIndex() const {
        int idx = 0;
        if (!rawValues.empty()) {
            if (fvaluePtr) {
                for (int i = 0; i < (int)rawValues.size(); ++i) {
                    if (std::fabs(rawValues[i] - *fvaluePtr) < 0.001f) { idx = i; break; }
                }
            } else if (valuePtr) {
                for (int i = 0; i < (int)rawValues.size(); ++i) {
                    if ((int)rawValues[i] == *valuePtr) { idx = i; break; }
                }
            }
        } else if (valuePtr) {
            idx = *valuePtr;
        }
        return idx;
    }

    [[nodiscard]] const char* labelAt(int step) const {
        switch (type) {
            case OptionType::Toggle: {
                const bool on = boolPtr && *boolPtr;
                return (step % 2 == 0 ? on : !on) ? "On" : "Off";
            }
            case OptionType::Cycle: {
                const int count = static_cast<int>(choices.size());
                if (count == 0)
                    return "";
                return choices[((cycleIndex() + step) % count + count) % count];
            }
            default:
                return nullptr;
        }
    }

    [[nodiscard]] const char* currentLabel() const {
        return labelAt(0);
    }

    struct Init {
        const char* label = "";
        const char* description = "";
        const char* note = "";
        OptionType type = OptionType::Toggle;
        RebindSource rebindSource = RebindSource::Any;
        std::vector<const char*> choices = {};
        std::vector<float> rawValues = {};
        const std::string actionText = "";
        float  sliderMin       = 0.0f;
        float  sliderMax       = 100;
        float  sliderStep      = 1.0f;
        int*   valuePtr        = nullptr;
        float* fvaluePtr       = nullptr;
        bool*  boolPtr         = nullptr;
        OptionUnit unit        = OptionUnit::None;
        bool   confirmOnChange = false;
        MenuTarget target      = MenuTarget::Both;
        int    rebindAction    = -1;
        int    rebindSlot      = 0;
        void (*onChange)(float newVal) = nullptr;
        int  (*validate)(float rawVal) = nullptr;
        bool (*visible)()              = nullptr;
    };

    MenuOption(Init i)
        : label(i.label), description(i.description), note(i.note), type(i.type)
        , rebindSource(i.rebindSource), rebindAction(i.rebindAction), rebindSlot(i.rebindSlot)
        , choices(std::move(i.choices)), rawValues(std::move(i.rawValues))
        , sliderMin(i.sliderMin), sliderMax(i.sliderMax), sliderStep(i.sliderStep)
        , valuePtr(i.valuePtr), fvaluePtr(i.fvaluePtr), boolPtr(i.boolPtr)
        , unit(i.unit), confirmOnChange(i.confirmOnChange), target(i.target)
        , onChange(i.onChange), validate(i.validate), visible(i.visible), actionText(i.actionText)
    {}
};

struct MenuCategory;

using MenuItem = std::variant<MenuOption, MenuCategory>;

struct MenuCategory {
    const char* label;
    const char* description = "";
    std::vector<MenuItem> contents;
    MenuTarget target = MenuTarget::Both;

    MenuCategory(const char* l, std::vector<MenuItem> items)
        : label(l), contents(std::move(items)) {}

    MenuCategory(const char* l, const char* d, std::vector<MenuItem> items, MenuTarget t = MenuTarget::Both)
        : label(l), description(d), contents(std::move(items)), target(t) {}

    template<typename T>
    void forEach(auto&& fn) const {
        for (const auto& item : contents) {
            if (auto* v = std::get_if<T>(&item)) fn(*v);
        }
    }

    const MenuOption& optionAt(int idx) const {
        return std::get<MenuOption>(contents[idx]);
    }
};

constexpr int MENU_VISIBLE_SLOTS = 6;
constexpr int MENU_JUMP_SIZE     = MENU_VISIBLE_SLOTS;

namespace cr::menu {
const std::vector<MenuItem>& rootItems();

const std::vector<MenuItem>& nativeItems();
}

struct NavFrame {
    const std::vector<MenuItem>* categoryList = nullptr;
    int categoryIdx  = -1;
    int cursorSlot   = 0;
    int scrollOffset = 0;
    const char* headerLabel = "Settings";
};

#endif