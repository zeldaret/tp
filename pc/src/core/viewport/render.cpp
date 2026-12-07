#include "f_pc/f_pc_base.h"
#include "rainfall/render/rf/renderer.h"

#include "cr/core/render/render.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/render/ortho.hpp"
#include "cr/menu/main_menu.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "m_Do/m_Do_graphic.h"
#include "d/d_menu_window.h"
#include "d/d_meter2_info.h"
#include "d/d_gameover.h"

namespace {
bool is3D = false;
double aspectOverride = 0.0;
bool isScale = false;

bool inNameScene() {
    return fpcM_SearchByName(fpcNm_NAME_SCENE_e) != nullptr;
}

bool inSaveGameOver() {
    dGameover_c* gAct = (dGameover_c*)fpcM_SearchByName(fpcNm_GAMEOVER_e);
    if (gAct == nullptr) return false;
    return gAct->isSaveScrn();
}

bool shouldToggleMenuScale(const dMw_c* menu) {
    // in-game options (custom settings), or the file-select settings once transition is fully black.
    const bool inOptions =
        (menu != nullptr && menu->isOptionsMenuActive()) ||
        cr::menu::main_menu::isSettingsOpaque();

    // in some menu, excluding the ring menu
    const bool otherMenuOpen =
        menu != nullptr && menu->isAnyMenuActive() && !menu->isRingMenuActive();

    return otherMenuOpen || inOptions || inNameScene() || inSaveGameOver();
}
}

namespace cr::render {
void setAspectRatio(const float aspectRatio) {
    rainfall::renderer::setGameAspectRatio(aspectRatio);
}

void setAspectRatio(const double aspectRatio) {
    rainfall::renderer::setGameAspectRatio(static_cast<f32>(aspectRatio));
}

void set3DScene(const bool truthy) {
    is3D = truthy;
}

bool is3DScene() {
    return is3D;
}

void setAspectRatio(AspectRatio value) {
    switch (value) {
    case DYNAMIC:
        break;
    case STANDARD:
        Config::display.width.value = 608;
        Config::display.height.value = 448;
        break;
    case WIDESCREEN:
        Config::display.width.value = 1920;
        Config::display.height.value = 1080;
        break;
    case ULTRAWIDE:
        Config::display.width.value = 2560;
        Config::display.height.value = 1080;
        break;
    }
}


double getAspectRatio() {
    if (aspectOverride > 0.0) {
        return aspectOverride;
    }

    const double ww = Config::display.aspect_ratio.value == AspectRatio::DYNAMIC ? rainfall::renderer::getWindowWidth()  : Config::display.width;
    const double wh = Config::display.aspect_ratio.value == AspectRatio::DYNAMIC ? rainfall::renderer::getWindowHeight() : Config::display.height;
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
    if (shouldToggleMenuScale(menu)) {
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

void overrideAspect(const double ratio) {
    aspectOverride = ratio;
    setAspectRatio(ratio);
}

void clearAspectOverride() {
    if (aspectOverride <= 0.0) {
        return;
    }

    aspectOverride = 0.0;
    setAspectRatio(getAspectRatio());
}

}
