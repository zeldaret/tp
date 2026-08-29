/**
 * d_debug_viewer_pc.cpp
 *
 * PC stub implementations for debug viewer functions.
 * The debug viewer was a GameCube/Wii development tool for rendering debug overlays.
 */

#include <dolphin/types.h>
#include <stdarg.h>

#include "JSystem/J3DGraphBase/J3DSys.h"
#include "d/d_debug_viewer.h"

void dDbVw_deleteDrawPacketList() {
    // No-op on PC
}

int dDbVw_Report(int x, int y, char const* fmt, ...) {
    (void)x;
    (void)y;
    (void)fmt;
    return 0;
}

void dDbVw_drawArrow(int, cXyz&, cXyz&, const GXColor&, u8, u8) {}
void dDbVw_drawCylinder(int, cXyz&, f32, f32, const GXColor&, u8) {}
void dDbVw_drawCylinderM(int, Mtx, const GXColor&, u8) {}
void dDbVw_drawPoint(int, cXyz&, const GXColor&, u8, u8) {}
void dDbVw_drawTriangle(int, cXyz*, const GXColor&, u8) {}
