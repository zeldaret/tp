#include "cr/core/render/ortho.hpp"
#include "cr/core/render/render.hpp"
#include "cr/core/config/config.hpp"

#include "d/d_com_inf_game.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"

namespace {

bool isFullWidth = false;

} // namespace

namespace cr::render::ortho {

bool isFullWidthOrtho() {
    return isFullWidth;
}

void fullWidthOrtho(J2DGrafContext* grafPort) {
    isFullWidth = 1;
    if (grafPort != nullptr) {
        grafPort->setPort();
    }
}

void unsetOrtho() {
    isFullWidth = 0;
}

void resetOrtho(J2DGrafContext* grafPort) {
    unsetOrtho();
    if (grafPort != nullptr) {
        grafPort->setPort();
    }
}

void toggleMenuScale(const bool toggle) {
    if (toggle) {
        if (isBaseRatio()) {
            // warn(port): not sure why this is necessary, otherwise there's a couple px gap on menus.
            // probably related to no longer using the Wii widescreen code path
            fullWidthOrtho(nullptr);
            mDoGph_gInf_c::offWide();
        } else {
            resetOrtho(nullptr);
            if (Config::display.scale_menus) {
                mDoGph_gInf_c::onWide();
            } else {
                mDoGph_gInf_c::offWide();
            }
        }
    } else {
        resetOrtho(nullptr);
        mDoGph_gInf_c::offWide();
    }
}

void correctScale(J2DPane* pane) {
    if (pane == NULL) {
        return;
    }

    f32 scaleX = 1.0f;
    if (Config::display.scale_menus) {
        const f32 kMaxAspect = 16.0f / 9.0f;
        const f32 aspect = std::min(mDoGph_gInf_c::getAspect(), kMaxAspect);
        scaleX = cr::render::BASE_GAME_RATIO / aspect;
    }

    pane->scale(scaleX, 1.0f);
}

}
