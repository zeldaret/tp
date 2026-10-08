#include "rainfall/render/rf/renderer.h"

#include "cr/core/render/render.hpp"
#include "cr/core/config/config.hpp"

#include "m_Do/m_Do_graphic.h"

namespace {

bool is3D = false;
double getBaseRatio() {
    return static_cast<double>(FB_WIDTH) / static_cast<double>(FB_HEIGHT);
}
}

namespace cr::render {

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

    return ratio > getBaseRatio() ? ratio : getBaseRatio();
}

void init() {
    mDoGph_gInf_c::offWide();
    mDoGph_gInf_c::offWideZoom();
}

void tickViewport() {
    rfRendererSetGameAspectRatio(getAspectRatio());
}

}
