#include "cr/core/render/viewport.hpp"
#include "cr/core/render/render.hpp"
#include "m_Do/m_Do_graphic.h"
#include "cr/core/render/ortho.hpp"

namespace {
J2DOrthoGraph* curGph = nullptr;

static inline f32 BaseAspect() { return static_cast<f32>(FB_WIDTH) / static_cast<f32>(FB_HEIGHT); }
}

namespace cr::render::viewport {

f32 mHUDLeftShiftK  = 0.0f;
f32 mHUDRightShiftK = 0.0f;
f32 mHUDYShift      = 0.0f;
f32 mHUDHeartsX = 0.0f, mHUDHeartsY = 0.0f;
f32 mHUDDpadX   = 0.0f, mHUDDpadY   = 0.0f;
f32 mHUDMapX    = 0.0f, mHUDMapY    = 0.0f;
f32 mHUDButtonsX = 0.0f, mHUDButtonsY = 0.0f;
f32 mHUDRupeesX  = 0.0f, mHUDRupeesY  = 0.0f;
f32 mHUDButtonAHorseGap = 27.67f;

f32 GetHUDPadX() {
    const f32 extra = (cr::render::getAspectRatio() - BaseAspect()) * static_cast<f32>(FB_HEIGHT);
    return extra > 0.0f ? extra * 0.5f : 0.0f;
}

f32 GetInteractPikariAspectWa() {
    return std::max(static_cast<f32>(cr::render::getAspectRatio()), BaseAspect());
}

f32 GetHUDOrthoW()    { return static_cast<f32>(FB_WIDTH) + 2.0f * GetHUDPadX(); }
f32 GetHUDOrthoMinX() { return -GetHUDPadX(); }
f32 GetHUDOrthoMaxX() { return static_cast<f32>(FB_WIDTH) + GetHUDPadX(); }
f32 GetHUDOrthoH()    { return static_cast<f32>(FB_HEIGHT); }
f32 GetHUDYShift()    { return mHUDYShift; }

f32 TvOrthoXToHudViewportX(const f32 i_tvOrthoX) {
    const f32 padX  = GetHUDPadX();
    const f32 vpW   = GetHUDOrthoW();
    const f32 tvMin = mDoGph_gInf_c::getMinXF();
    const f32 tvW   = mDoGph_gInf_c::getWidthF();
    if (tvW <= 0.0f) return i_tvOrthoX;
    return -padX + (i_tvOrthoX - tvMin) / tvW * vpW;
}

f32 ScaleHUDXLeft(const f32 x) {
    return x - GetHUDPadX() * mHUDLeftShiftK;
}

f32 ScaleHUDXRight(const f32 x) {
    return x + GetHUDPadX() * mHUDRightShiftK;
}

f32 StretchHUDX(const f32 x) {
    const f32 center = static_cast<f32>(FB_WIDTH) * 0.5f;
    return (x - center) * (GetHUDOrthoW() / static_cast<f32>(FB_WIDTH)) + center;
}

J2DOrthoGraph* beginFrame(J2DScreen* screen, const bool setViewport, const bool fullWidth, const bool correctHudX) {
    if (cr::render::is3DScene()) {
        if (fullWidth) cr::render::ortho::fullWidthOrtho(nullptr);
        if (curGph == nullptr) {
            curGph = new J2DOrthoGraph(0.0f, 0.0f, static_cast<f32>(FB_WIDTH), static_cast<f32>(FB_HEIGHT), -1.0f, 1.0f);
        }
        const f32 padX = GetHUDPadX();
        const f32 vpW  = GetHUDOrthoW();
        curGph->setOrtho(-padX, 0.0f, vpW, static_cast<f32>(FB_HEIGHT), -1.0f, 1.0f);
        curGph->setPort();
        if (setViewport) GXSetViewport(-padX, 0.0f, vpW, static_cast<f32>(FB_HEIGHT), 0.0f, 1.0f);
        curGph->setup2D();
        if (screen != nullptr) {
            screen->draw(correctHudX ? padX : 0.0f, GetHUDYShift(), curGph);
        }
    }
    return curGph;
}

void scissorInPort(J2DGrafContext* port, f32 x, f32 y, f32 w, f32 h) {
    f32 vpX, widthScale;
    if (static_cast<J2DOrthoGraph*>(port)->getPillarbox(&vpX, &widthScale)) {
        x = vpX + (x - port->getBounds()->i.x) * widthScale;
        w *= widthScale;
    }
    port->scissor(x, y, w, h);
}

f32 getAspectWidthScale() {
    const f32 padX = GetHUDPadX();
    return (f32)FB_WIDTH / ((f32)FB_WIDTH + 2.0f * padX);
}

void end() {
    cr::render::ortho::resetOrtho(curGph);
    GXSetViewport(0.0f, 0.0f, FB_WIDTH, static_cast<f32>(FB_HEIGHT), 0.0f, 1.0f);
}

}
