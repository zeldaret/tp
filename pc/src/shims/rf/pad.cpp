#include "rainfall/input/backend/input_backend.h"
#include "rainfall/input/gamepad.h"
#include "rainfall/input/local_source.hpp"

#include "cr/cr.hpp"
#include "cr/core/config/config.hpp"

void cr::rf::input::rcvEvents(void* event) {
    rfInputProcessEvent(event);
}

void cr::rf::input::init() {
    rfGamepadInitAttached();
    rainfall::pad::InitLocalSources();
    rainfall::pad::UpdateGamepadAssignments();

    Config::input.resetDefaults();
    Config::input.registerWithRainfall();
}

void cr::rf::input::tick() {
        rainfall::pad::TickAll();
        rainfall::pad::UpdateGamepadAssignments();
}