/**
 * d_debug_viewer_pc.cpp
 *
 * PC stub implementations for debug viewer functions.
 * The debug viewer was a GameCube/Wii development tool for rendering debug overlays.
 */

#include <dolphin/types.h>
#include <stdarg.h>

void dDbVw_deleteDrawPacketList() {
    // No-op on PC
}

int dDbVw_Report(int x, int y, char const* fmt, ...) {
    (void)x;
    (void)y;
    (void)fmt;
    return 0;
}

// Forward declarations for types
struct cXyz;
struct _GXColor;

void dDbVw_drawArrow(int, cXyz&, cXyz&, _GXColor const&, unsigned char, unsigned char) {}
void dDbVw_drawCylinder(int, cXyz&, float, float, _GXColor const&, unsigned char) {}
void dDbVw_drawCylinderM(int, float (*) [4], _GXColor const&, unsigned char) {}
void dDbVw_drawPoint(int, cXyz&, _GXColor const&, unsigned char, unsigned char) {}
void dDbVw_drawTriangle(int, cXyz*, _GXColor const&, unsigned char) {}
