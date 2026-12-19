#include "cr/input/gyro.hpp"
#include "cr/core/config/config.hpp"
#ifdef __SWITCH__
extern "C" {
#include <switch/arm/counter.h>
#include <switch/services/hid.h>
}
#else
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_sensor.h>
#include <SDL3/SDL_timer.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
float rateYaw = 0.0f;
float ratePitch = 0.0f;
float smoothYaw = 0.0f;
float smoothPitch = 0.0f;
std::uint64_t lastTimestampNs = 0;
std::uint64_t lastAccelNs = 0;
float gravity[3] = {0.0f, 0.0f, 0.0f};
bool haveGravity = false;
std::uint64_t lastSampleNs = 0;
float lastGyro[3] = {0.0f, 0.0f, 0.0f};

constexpr std::uint64_t staleSampleNs = 100000000;
constexpr std::uint64_t silentSensorNs = 1000000000;

std::uint64_t hostNowNs() {
#ifdef __SWITCH__
    return armTicksToNs(armGetSystemTick());
#else
    return SDL_GetTicksNS();
#endif
}

void resetMotion() {
    rateYaw = 0.0f;
    ratePitch = 0.0f;
    smoothYaw = 0.0f;
    smoothPitch = 0.0f;
    lastTimestampNs = 0;
    lastAccelNs = 0;
    haveGravity = false;
    lastSampleNs = 0;
}

float worldYawRate(const float* gyro) {
    float mag = std::sqrt(gravity[0] * gravity[0] + gravity[1] * gravity[1] + gravity[2] * gravity[2]);
    if (!haveGravity || mag < 1.0f) {
        return gyro[1];
    }
    return (gyro[0] * gravity[0] + gyro[1] * gravity[1] + gyro[2] * gravity[2]) / mag;
}

void processAccel(const float* data, std::uint64_t timestampNs) {
    float dt = lastAccelNs > 0 ? (float)(timestampNs - lastAccelNs) * 1e-9f : 0.0f;
    lastAccelNs = timestampNs;

    if (!haveGravity || dt <= 0.0f || dt > 0.5f) {
        gravity[0] = data[0];
        gravity[1] = data[1];
        gravity[2] = data[2];
        haveGravity = true;
        return;
    }

    float alpha = 1.0f - std::exp(-dt * 6.0f);
    for (int i = 0; i < 3; i++) {
        gravity[i] += (data[i] - gravity[i]) * alpha;
    }
}

bool isRepeatedSample(const float* gyro) {
    return lastSampleNs != 0 && std::equal(gyro, gyro + 3, lastGyro);
}

void processGyro(const float* data, std::uint64_t timestampNs) {
    if (isRepeatedSample(data)) {
        return;
    }
    std::copy(data, data + 3, lastGyro);

    float dt = lastTimestampNs > 0 ? (float)(timestampNs - lastTimestampNs) * 1e-9f : 1.0f / 60.0f;
    lastTimestampNs = timestampNs;

    float yaw = worldYawRate(data);
    float pitch = data[0];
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
    lastSampleNs = hostNowNs();
}

#ifndef __SWITCH__
void setSensorEnabled(SDL_Gamepad* pad, SDL_SensorType sensor, bool enabled) {
    if (SDL_GamepadHasSensor(pad, sensor)) {
        SDL_SetGamepadSensorEnabled(pad, sensor, enabled);
    }
}

void setMotionEnabled(SDL_Gamepad* pad, bool enabled) {
    setSensorEnabled(pad, SDL_SENSOR_GYRO, enabled);
    setSensorEnabled(pad, SDL_SENSOR_ACCEL, enabled);
}

bool sensorsAreSilent() {
    return Config::input.gyro_enabled && hostNowNs() - lastSampleNs > silentSensorNs;
}
#endif

#ifdef __SWITCH__
constexpr float radiansPerRevolution = 6.2831853f;
constexpr float standardGravity = 9.80665f;

HidSixAxisSensorHandle handheldHandle{};
HidSixAxisSensorHandle fullKeyHandle{};
HidSixAxisSensorHandle joyDualHandles[2]{};
bool sensorsStarted = false;
std::uint64_t lastSamplingNumber = 0;

void startSensors() {
    hidGetSixAxisSensorHandles(&handheldHandle, 1, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);
    hidGetSixAxisSensorHandles(&fullKeyHandle, 1, HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey);
    hidGetSixAxisSensorHandles(joyDualHandles, 2, HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual);
    hidStartSixAxisSensor(handheldHandle);
    hidStartSixAxisSensor(fullKeyHandle);
    hidStartSixAxisSensor(joyDualHandles[0]);
    hidStartSixAxisSensor(joyDualHandles[1]);
    sensorsStarted = true;
}

const HidSixAxisSensorHandle* activeHandle() {
    if (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld) {
        return &handheldHandle;
    }
    const u32 style = hidGetNpadStyleSet(HidNpadIdType_No1);
    if (style & HidNpadStyleTag_NpadFullKey) {
        return &fullKeyHandle;
    }
    if (style & HidNpadStyleTag_NpadJoyDual) {
        return &joyDualHandles[1];
    }
    return nullptr;
}

void pollSensors() {
    if (!sensorsStarted) {
        startSensors();
    }
    const HidSixAxisSensorHandle* handle = activeHandle();
    if (handle == nullptr) {
        resetMotion();
        return;
    }
    HidSixAxisSensorState state{};
    if (hidGetSixAxisSensorStates(*handle, &state, 1) != 1 || state.sampling_number == lastSamplingNumber) {
        return;
    }
    lastSamplingNumber = state.sampling_number;

    const std::uint64_t timestampNs = hostNowNs();
    const float accel[3] = {
        state.acceleration.x * standardGravity,
        state.acceleration.y * standardGravity,
        state.acceleration.z * standardGravity,
    };
    const float gyro[3] = {
        state.angular_velocity.x * radiansPerRevolution,
        state.angular_velocity.y * radiansPerRevolution,
        state.angular_velocity.z * radiansPerRevolution,
    };
    processAccel(accel, timestampNs);
    processGyro(gyro, timestampNs);
}
#endif
}

namespace cr::input::gyro {
void processEvent(void* event) {
#ifdef __SWITCH__
    (void)event;
#else
    const SDL_Event* e = static_cast<const SDL_Event*>(event);
    if (e->type == SDL_EVENT_GAMEPAD_ADDED || e->type == SDL_EVENT_GAMEPAD_REMOVED) {
        resetMotion();
        return;
    }
    if (e->type != SDL_EVENT_GAMEPAD_SENSOR_UPDATE) {
        return;
    }
    if (e->gsensor.sensor == SDL_SENSOR_ACCEL) {
        processAccel(e->gsensor.data, e->gsensor.sensor_timestamp);
        return;
    }
    if (e->gsensor.sensor == SDL_SENSOR_GYRO) {
        processGyro(e->gsensor.data, e->gsensor.sensor_timestamp);
    }
#endif
}

void tick() {
#ifdef __SWITCH__
    pollSensors();
#else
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
    const bool silent = sensorsAreSilent();
    for (int i = 0; i < count; i++) {
        SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
        if (!pad) {
            continue;
        }
        if (silent) {
            setMotionEnabled(pad, false);
        }
        setMotionEnabled(pad, true);
    }
    SDL_free(ids);
#endif
}

bool getAimRate(float* outYaw, float* outPitch) {
    if (!Config::input.gyro_enabled) {
        return false;
    }
    if (lastSampleNs == 0 || hostNowNs() - lastSampleNs > staleSampleNs) {
        *outYaw = 0.0f;
        *outPitch = 0.0f;
        return true;
    }
    *outYaw = rateYaw;
    *outPitch = ratePitch;
    return true;
}
}
