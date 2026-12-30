#pragma once

#include <cstdint>

namespace cr::vdt {

constexpr int MAX_SIM_RATE = 120;

bool exceedsNativeRate(int fps);
int simRateForFPS(float fps);
void setSimRate(int rate);
void requestSimRate(int rate);
void setEnabled(bool enabled);
bool isEnabled();
void setAdaptive(bool adaptive);
int getSimRate();
int getRequestedRate();
void commit();

void setStaleMode(int mode);
int getStaleMode();

void setPaused(bool paused);
bool isPaused();

void setForcedVDT(float dt);
void clearForcedVDT();
float getForcedVDT();
bool isForcedVDT();

float fps();
void setFPS(float value);

void reportFrame(uint64_t frameNs, uint64_t workNs);

float get();
uint64_t getStepNs();

}  // namespace cr::vdt

#define DELTA_TIME (cr::vdt::get())
