#pragma once

#ifndef VIEWPORT_H
#define VIEWPORT_H

#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"

namespace cr::render::viewport {

extern f32 mHUDLeftShiftK;
extern f32 mHUDRightShiftK;
extern f32 mHUDYShift;
extern f32 mHUDHeartsX, mHUDHeartsY;
extern f32 mHUDDpadX, mHUDDpadY;
extern f32 mHUDMapX, mHUDMapY;
extern f32 mHUDButtonsX, mHUDButtonsY;
extern f32 mHUDRupeesX, mHUDRupeesY;
extern f32 mHUDButtonAHorseGap;

f32 GetHUDPadX();
f32 GetInteractPikariAspectWa();
f32 GetHUDOrthoW();
f32 GetHUDOrthoMinX();
f32 GetHUDOrthoMaxX();
f32 GetHUDOrthoH();
f32 GetHUDYShift();
f32 TvOrthoXToHudViewportX(f32 i_tvOrthoX);
f32 ScaleHUDXLeft(f32 x);
f32 ScaleHUDXRight(f32 x);
f32 StretchHUDX(f32 x);

f32 getAspectWidthScale();
void scissorInPort(J2DGrafContext* port, f32 x, f32 y, f32 w, f32 h);
J2DOrthoGraph* beginFrame(J2DScreen* screen, bool setViewport = true, bool fullWidth = true, bool correctHudX = false);
void end();

};

#endif
