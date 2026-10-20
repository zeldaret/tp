#include "cr/input/dpad.hpp"
#include "m_Do/m_Do_controller_pad.h"
#include <array>

namespace {
std::array<int, cr::input::dpad::DPAD_COUNT>  dpadFrames = {};
std::array<bool, cr::input::dpad::DPAD_COUNT> dpadFired  = {};
constexpr int INPUT_HOLD_DELAY  = 20; // todo: configurable ?
constexpr int INPUT_HOLD_REPEAT = 10;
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
            dpadFrames[i] = 0;
            continue;
        }

        const int frames = ++dpadFrames[i];
        const bool repeats = i == DPAD_UP || i == DPAD_DOWN;
        dpadFired[i] = frames == 1 ||
            (repeats && frames >= INPUT_HOLD_DELAY && (frames - INPUT_HOLD_DELAY) % INPUT_HOLD_REPEAT == 0);
    }
}

int  heldFrames(DpadDir dir) { return dpadFrames[dir]; }
bool isHeld(DpadDir dir)     { return dpadFired[dir] && enabled;  }

}
