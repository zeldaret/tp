#pragma once

namespace cr::render {

void set3DScene(bool truthy);
bool is3DScene();
double getAspectRatio();
void init();
void tickViewport();

}