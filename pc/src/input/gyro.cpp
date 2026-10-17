#include "cr/input/gyro.hpp"
#include "cr/core/config/config.hpp"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_sensor.h>
#include <cmath>

namespace {
float rateYaw = 0.0f;
float ratePitch = 0.0f;
float smoothYaw = 0.0f;
float smoothPitch = 0.0f;
Uint64 lastTimestampNs = 0;
}

namespace cr::input::gyro {
void processEvent(void* event) {
    const SDL_Event* e = static_cast<const SDL_Event*>(event);
    if (e->type != SDL_EVENT_GAMEPAD_SENSOR_UPDATE || e->gsensor.sensor != SDL_SENSOR_GYRO) {
        return;
    }

    float dt = lastTimestampNs > 0 ? (float)(e->gsensor.sensor_timestamp - lastTimestampNs) * 1e-9f
                                   : 1.0f / 60.0f;
    lastTimestampNs = e->gsensor.sensor_timestamp;

    float yaw = e->gsensor.data[1];
    float pitch = e->gsensor.data[0];
    if (!Config::input.gyro_invert_x) {
        yaw = -yaw;
    }
    if (!Config::input.gyro_invert_y) {
        pitch = -pitch;
    }

    const float deadzone = 0.02f;
    if (std::fabs(yaw) < deadzone) {
        yaw = 0.0f;
        smoothYaw = 0.0f;
    }
    if (std::fabs(pitch) < deadzone) {
        pitch = 0.0f;
        smoothPitch = 0.0f;
    }

    float alpha = 1.0f - std::exp(-dt * 20.0f);
    smoothYaw += (yaw - smoothYaw) * alpha;
    smoothPitch += (pitch - smoothPitch) * alpha;
    rateYaw = smoothYaw;
    ratePitch = smoothPitch;
}

void tick() {
    static int frames = 0;
    if (++frames < 30) {
        return;
    }
    frames = 0;

    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (!ids) {
        return;
    }
    for (int i = 0; i < count; i++) {
        SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
        if (pad && SDL_GamepadHasSensor(pad, SDL_SENSOR_GYRO) &&
            !SDL_GamepadSensorEnabled(pad, SDL_SENSOR_GYRO))
        {
            SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_GYRO, true);
        }
    }
    SDL_free(ids);
}

bool getAimRate(float* outYaw, float* outPitch) {
    if (!Config::input.gyro_enabled) {
        return false;
    }
    *outYaw = rateYaw;
    *outPitch = ratePitch;
    return true;
}
}
