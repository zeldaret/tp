#pragma once

namespace cr::input::dpad {
enum DpadDir {
    DPAD_UP,
    DPAD_DOWN,
    DPAD_LEFT,
    DPAD_RIGHT,
    DPAD_COUNT,
};

void update();
bool isHeld(DpadDir dir);
int  heldFrames(DpadDir dir);
void enable(bool yes);
bool isEnabled();
}
