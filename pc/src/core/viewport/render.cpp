#include "rainfall/render/rf/renderer.h"

#include "cr/core/render/render.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/render/ortho.hpp"

#include "m_Do/m_Do_graphic.h"
#include "d/d_menu_window.h"
#include "d/d_meter2_info.h"

namespace {
bool is3D = false;
bool isScale = false;
}

namespace cr::render {
void setAspectRatio(const float aspectRatio) {
    rfRendererSetGameAspectRatio(aspectRatio);
}

void setAspectRatio(const double aspectRatio) {
    rfRendererSetGameAspectRatio(static_cast<f32>(aspectRatio));
}

void set3DScene(const bool truthy) {
    is3D = truthy;
}

bool is3DScene() {
    return is3D;
}

double getAspectRatio() {
    const double ww = Config::display.dynamic_resolution ? rfRendererGetWindowWidth()  : Config::display.width;
    const double wh = Config::display.dynamic_resolution ? rfRendererGetWindowHeight() : Config::display.height;
    const double ratio = ww / wh;

    return ratio > BASE_GAME_RATIO ? ratio : BASE_GAME_RATIO;
}

void init() {
    mDoGph_gInf_c::offWide();
    mDoGph_gInf_c::offWideZoom();
}

void tickViewport() {
    setAspectRatio(getAspectRatio());

    dMw_c* menu = dMeter2Info_getMenuWindowClass();
    if ((menu != nullptr && menu->isAnyMenuActive() && !menu->isRingMenuActive()) || fpcM_SearchByName(fpcNm_NAME_SCENE_e)) {
        ortho::toggleMenuScale(true);
        isScale = true;
    } else {
        ortho::toggleMenuScale(false);
        isScale = false;
    }
}

bool isMenuScale() {
    return isScale;
}

}
