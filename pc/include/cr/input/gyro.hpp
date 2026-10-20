#pragma once

namespace cr::input::gyro {
void processEvent(void* event);
void tick();
bool getAimRate(float* outYaw, float* outPitch);
}
