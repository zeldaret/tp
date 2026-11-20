#include "cr/input/gyro.hpp"
#include "cr/core/config/config.hpp"

#ifdef __SWITCH__
namespace cr::input::gyro {
void processEvent(void* event) {
    (void)event;
}

void tick() {
}

bool getAimRate(float* outYaw, float* outPitch) {
    (void)outYaw;
    (void)outPitch;
    return false;
}
}
#else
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
Uint64 lastAccelNs = 0;
float gravity[3] = {0.0f, 0.0f, 0.0f};
bool haveGravity = false;

float worldYawRate(const float* gyro) {
    float mag = std::sqrt(gravity[0] * gravity[0] + gravity[1] * gravity[1] + gravity[2] * gravity[2]);
    if (!haveGravity || mag < 1.0f) {
        return gyro[1];
    }
    return (gyro[0] * gravity[0] + gyro[1] * gravity[1] + gyro[2] * gravity[2]) / mag;
}

void processAccel(const SDL_GamepadSensorEvent& sensor) {
    float dt = lastAccelNs > 0 ? (float)(sensor.sensor_timestamp - lastAccelNs) * 1e-9f : 0.0f;
    lastAccelNs = sensor.sensor_timestamp;

    if (!haveGravity || dt <= 0.0f || dt > 0.5f) {
        gravity[0] = sensor.data[0];
        gravity[1] = sensor.data[1];
        gravity[2] = sensor.data[2];
        haveGravity = true;
        return;
    }

    float alpha = 1.0f - std::exp(-dt * 6.0f);
    for (int i = 0; i < 3; i++) {
        gravity[i] += (sensor.data[i] - gravity[i]) * alpha;
    }
}
}

namespace cr::input::gyro {
void processEvent(void* event) {
    const SDL_Event* e = static_cast<const SDL_Event*>(event);
    if (e->type != SDL_EVENT_GAMEPAD_SENSOR_UPDATE) {
        return;
    }
    if (e->gsensor.sensor == SDL_SENSOR_ACCEL) {
        processAccel(e->gsensor);
        return;
    }
    if (e->gsensor.sensor != SDL_SENSOR_GYRO) {
        return;
    }

    float dt = lastTimestampNs > 0 ? (float)(e->gsensor.sensor_timestamp - lastTimestampNs) * 1e-9f
                                   : 1.0f / 60.0f;
    lastTimestampNs = e->gsensor.sensor_timestamp;

    float yaw = worldYawRate(e->gsensor.data);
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
        if (!pad) {
            continue;
        }
        if (SDL_GamepadHasSensor(pad, SDL_SENSOR_GYRO) && !SDL_GamepadSensorEnabled(pad, SDL_SENSOR_GYRO)) {
            SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_GYRO, true);
        }
        if (SDL_GamepadHasSensor(pad, SDL_SENSOR_ACCEL) && !SDL_GamepadSensorEnabled(pad, SDL_SENSOR_ACCEL)) {
            SDL_SetGamepadSensorEnabled(pad, SDL_SENSOR_ACCEL, true);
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
#endif
