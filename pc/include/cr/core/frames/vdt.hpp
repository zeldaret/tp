#pragma once

#include <cstdint>

namespace cr::vdt {

constexpr int MAX_SIM_RATE = 120;

int simRateForFPS(float fps);
void setSimRate(int rate);
int getSimRate();
int getRequestedRate();
void commit();

void setStaleMode(int mode);
int getStaleMode();

void setForcedVDT(float dt);
float getForcedVDT();
bool isForcedVDT();

float fps();
void setFPS(float value);

void reportFrame(uint64_t frameNs, uint64_t workNs);

float get();
uint64_t getStepNs();

}  // namespace cr::vdt

#define DELTA_TIME (cr::vdt::get())
