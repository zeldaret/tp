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

void setWide(const bool truthy) {
    truthy ? mDoGph_gInf_c::onWide()     :     mDoGph_gInf_c::offWide();
    truthy ? mDoGph_gInf_c::onWideZoom() : mDoGph_gInf_c::offWideZoom();
}

void tickViewport() {
    double ratio = getAspectRatio();

    if (ratio == getBaseRatio()) {
        setWide(false);
        return;
    }

    bool wide = is3DScene();
    if (wide != mDoGph_gInf_c::isWide()) {
        setWide(wide);
    }

    rfRendererSetGameAspectRatio(ratio);
}

}
