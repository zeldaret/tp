#pragma once

namespace cr::vdt {

void setStaleMode(int mode);
int getStaleMode();
int doUpdateLogic();

void setTargetFPS(float fps);
float getTargetFPS();

void setSelectedFramerate(float fps);
float getSelFramerate();

void setForcedVDT(float dt);
float getForcedVDT();
bool isForcedVDT();

void setSimulationDelta(float simulationFPS);
float snapSimulationFPS(float fps);
void clearSimulationDelta();

void resetVirtualTickAccum();

float fps();
void setFPS(float value);

void update();

float get();

} // namespace cr::vdt
