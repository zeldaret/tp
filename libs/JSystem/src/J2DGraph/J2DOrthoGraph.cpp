#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include <dolphin/gx.h>

#if PLATFORM_PC
#include "cr/core/render/ortho.hpp"
#include "cr/core/render/render.hpp"
#include "cr/interp/interp.hpp"
#endif

J2DOrthoGraph::J2DOrthoGraph() : J2DGrafContext(0, 0, 0, 0) {
    this->setLookat();
}

J2DOrthoGraph::J2DOrthoGraph(f32 x, f32 y, f32 width, f32 height, f32 far, f32 near)
    : J2DGrafContext(x, y, width, height) {
    mOrtho = JGeometry::TBox2<f32>(0, 0, width, height);
    mNear = -near;
    mFar = -far;
    this->setLookat();
}

#ifdef PLATFORM_PC
bool J2DOrthoGraph::getPillarbox(f32* o_viewportX, f32* o_widthScale) {
    float wa = cr::render::getAspectRatio();
    float orthoW = mOrtho.f.x - mOrtho.i.x;
    float orthoH = mOrtho.f.y - mOrtho.i.y;
    float boundsW = mBounds.f.x - mBounds.i.x;
    float boundsH = mBounds.f.y - mBounds.i.y;
    if (wa >= 1.3f && cr::render::is3DScene() && !cr::render::ortho::isFullWidthOrtho() && boundsW > 0 && boundsH > 0 && orthoW > 0 && orthoH > 0) {
        float targetW = orthoW * boundsH * 608.0f / (448.0f * orthoH * wa);
        if (targetW < boundsW) {
            float vpX = mBounds.i.x + (boundsW - targetW) / 2.0f;
            if (vpX < 0) vpX = 0;
            *o_viewportX = vpX;
            *o_widthScale = targetW / boundsW;
            return true;
        }
    }
    return false;
}
#endif

void J2DOrthoGraph::setPort() {
    this->J2DGrafContext::setPort();
#ifdef PLATFORM_PC
    {
        float vpX, widthScale;
        if (getPillarbox(&vpX, &widthScale)) {
            GXSetViewport(vpX, mBounds.i.y >= 0 ? mBounds.i.y : 0, (mBounds.f.x - mBounds.i.x) * widthScale,
                          mBounds.f.y - mBounds.i.y, 0.0f, 1.0f);
        }
    }
#endif
    C_MTXOrtho(mMtx44, mOrtho.i.y, mOrtho.f.y, mOrtho.i.x, mOrtho.f.x, mNear, mFar);
    GXSetProjection(mMtx44, GX_ORTHOGRAPHIC);
}

void J2DOrthoGraph::setOrtho(JGeometry::TBox2<f32> const& bounds, f32 far, f32 near) {
    mOrtho = bounds;
    mNear = -near;
    mFar = -far;
}

void J2DOrthoGraph::setLookat() {
    MTXIdentity(mPosMtx);
    GXLoadPosMtxImm(mPosMtx, 0);
}

void J2DOrthoGraph::scissorBounds(JGeometry::TBox2<f32>* param_0,
                                  JGeometry::TBox2<f32> const* param_1) {
    f32 widthPower = this->getWidthPower();
    f32 heightPower = this->getHeightPower();
    f32 ix = mBounds.i.x >= 0 ? mBounds.i.x : 0;
    f32 iy = mBounds.i.y >= 0 ? mBounds.i.y : 0;
    f32 f0 = ix + widthPower * (param_1->i.x - mOrtho.i.x);
    f32 f2 = ix + widthPower * (param_1->f.x - mOrtho.i.x);
    f32 f1 = iy + heightPower * (param_1->i.y - mOrtho.i.y);
    f32 f3 = iy + heightPower * (param_1->f.y - mOrtho.i.y);
    param_0->set(f0, f1, f2, f3);
    param_0->intersect(mScissorBounds);
}

void J2DDrawLine(f32 x1, f32 y1, f32 x2, f32 y2, JUtility::TColor color,
                 int line_width) {
    J2DOrthoGraph oGrph;
    oGrph.setLineWidth(line_width);
    oGrph.setColor(color);
    oGrph.moveTo(x1, y1);
    oGrph.lineTo(x2, y2);
}

void J2DFillBox(f32 x, f32 y, f32 width, f32 height, JUtility::TColor color) {
    J2DFillBox(JGeometry::TBox2<f32>(x, y, x + width, y + height),
               color);
}

void J2DFillBox(JGeometry::TBox2<f32> const& box, JUtility::TColor color) {
    J2DOrthoGraph oGrph;
    oGrph.setColor(color);
    oGrph.fillBox(box);
}

void J2DDrawFrame(f32 x, f32 y, f32 width, f32 height, JUtility::TColor color,
                  u8 line_width) {
    J2DDrawFrame(JGeometry::TBox2<f32>(x, y, x + width, y + height),
                 color, line_width);
}

void J2DDrawFrame(JGeometry::TBox2<f32> const& box, JUtility::TColor color, u8 line_width) {
    J2DOrthoGraph oGrph;
    oGrph.setColor(color);
    oGrph.setLineWidth(line_width);
#if PLATFORM_PC
    const float cur[4] = {box.i.x, box.i.y, box.f.x, box.f.y};
    float out[4];
    if (cr::interp::resolveSequenced(1, cur, out, 400.0f)) {
        oGrph.drawFrame(JGeometry::TBox2<f32>(out[0], out[1], out[2], out[3]));
        return;
    }
#endif
    oGrph.drawFrame(box);
}
