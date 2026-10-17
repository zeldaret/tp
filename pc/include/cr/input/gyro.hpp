#pragma once

namespace cr::input::gyro {
void processEvent(void* event);
bool getAimRate(float* outYaw, float* outPitch);
}
