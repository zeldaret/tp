#include "cr/core/input/setup.hpp"

#include "cr/input/dpad.hpp"
#include "cr/input/gyro.hpp"
#include "rainfall/input/backend/input_backend.h"
#include "rainfall/input/gamepad.h"
#include "rainfall/input/local_source.hpp"

#include "cr/core/config/config.hpp"

#if PC_MOD
#include "cr/mod/api/microphone.hpp"
#endif

#if PLATFORM_ANDROID
#include "cr/input/touch/touch_overlay_android.hpp"
#endif

void cr::input::ProcessEvent(void* event) {
    cr::input::gyro::processEvent(event);
    rfInputProcessEvent(event);
#if PC_MOD
    mod::api::MicrophoneManager::instance().handleEvent(static_cast<const SDL_Event*>(event));
#endif
}

void cr::input::Initialize() {
#if PLATFORM_ANDROID
    cr::input::touch::android::Install();
#endif
    rfGamepadInitAttached();
    rainfall::pad::InitLocalSources();
    rainfall::pad::UpdateGamepadAssignments();
    
    Config::input.registerWithRainfall();
}

void cr::input::Tick() {
    rainfall::pad::TickAll();
    rainfall::pad::UpdateGamepadAssignments();
    cr::input::dpad::update();
    cr::input::gyro::tick();
}
