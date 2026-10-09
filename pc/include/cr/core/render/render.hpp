#pragma once

namespace cr::render {
constexpr double BASE_GAME_RATIO = 608.0 / 448.0;

void setAspectRatio(float aspectRatio);
void setAspectRatio(double aspectRatio);
void set3DScene(bool truthy);
bool is3DScene();
double getAspectRatio();
void init();
void tickViewport();

inline bool isBaseRatio() {
    return getAspectRatio() == BASE_GAME_RATIO;
}
bool isMenuScale();

}
