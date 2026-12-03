#include "cr/input/dpad.hpp"
#include "cr/core/frames/vdt.hpp"
#include "m_Do/m_Do_controller_pad.h"
#include <array>
#include <cmath>

namespace {
std::array<float, cr::input::dpad::DPAD_COUNT> dpadFrames = {};
std::array<bool, cr::input::dpad::DPAD_COUNT> dpadFired  = {};
constexpr float INPUT_HOLD_DELAY  = 20.0f; // todo: configurable ?
constexpr float INPUT_HOLD_REPEAT = 10.0f;
bool enabled = true;
}

namespace cr::input::dpad {
void enable(bool yes) { enabled = yes;  }
bool isEnabled()      { return enabled; }

void update() {
    const bool held[DPAD_COUNT] = {
        mDoCPd_c::getHoldUp(PAD_1) != 0,
        mDoCPd_c::getHoldDown(PAD_1) != 0,
        mDoCPd_c::getHoldLeft(PAD_1) != 0,
        mDoCPd_c::getHoldRight(PAD_1) != 0,
    };

    for (int i = 0; i < DPAD_COUNT; i++) {
        dpadFired[i] = false;
        if (!held[i]) {
            dpadFrames[i] = 0.0f;
            continue;
        }

        if (dpadFrames[i] == 0.0f) {
            dpadFrames[i] = 1.0f;
            dpadFired[i] = true;
            continue;
        }

        const float previous = dpadFrames[i];
        const float frames = previous + DELTA_TIME;
        dpadFrames[i] = frames;
        const bool repeats = i == DPAD_UP || i == DPAD_DOWN;
        dpadFired[i] = repeats && frames >= INPUT_HOLD_DELAY &&
            std::floor((frames - INPUT_HOLD_DELAY) / INPUT_HOLD_REPEAT) !=
                std::floor((previous - INPUT_HOLD_DELAY) / INPUT_HOLD_REPEAT);
    }
}

int  heldFrames(DpadDir dir) { return (int)dpadFrames[dir]; }
bool isHeld(DpadDir dir)     { return dpadFired[dir] && enabled;  }

}
