#pragma once

#include <rainfall/input/input.h>
#include <rainfall/input/pad.hpp>

namespace cr::input {
    enum class InputBlocker : unsigned {
        Menu = 1,
        Freecam = 2,
    };

    void Initialize();
    void Tick();
    void ProcessEvent(void* event);
    void SetGameInputBlocked(InputBlocker blocker, bool blocked);
    bool IsGameInputBlockedBy(InputBlocker blocker);
    void SetMaskedButtons(unsigned buttons);
    bool ReadRawPad(int channel, rainfall::pad::Status* out);
    bool PollBindingCapture(bool keyboard, bool gamepad, rainfall::input::Binding& captured);
}
