#pragma once

#include <rainfall/input/input.h>

namespace cr::input {
    void Initialize();
    void Tick();
    void ProcessEvent(void* event);
    void SetGameInputBlocked(bool blocked);
    bool PollBindingCapture(bool keyboard, bool gamepad, RF_InputBinding& captured);
}
