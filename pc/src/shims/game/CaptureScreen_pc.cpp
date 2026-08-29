/**
 * CaptureScreen_pc.cpp
 *
 * PC stub implementations for screen capture projection dividers.
 * These were GameCube devkit features for capturing screen regions.
 */

#include "CaptureScreen.h"

CProjectionDivider::CProjectionDivider(s32 x, s32 y) {
    field_0x18 = x;
    field_0x1c = y;
    field_0x0 = field_0x4 = field_0x8 = field_0xc = field_0x10 = field_0x14 = 0.0f;
}

f32 CProjectionDivider::calcDivRatioH(s32) const {
    return 1.0f;
}

f32 CProjectionDivider::calcDivRatioV(s32) const {
    return 1.0f;
}

CPerspDivider::CPerspDivider(const Mtx44& mtx, s32 x, s32 y) : CProjectionDivider(x, y) {
    (void)mtx;
}

void CPerspDivider::divide(Mtx44& out, s32 x, s32 y) const {
    (void)out;
    (void)x;
    (void)y;
}

COrthoDivider::COrthoDivider(const Mtx44& mtx, s32 x, s32 y) : CProjectionDivider(x, y) {
    (void)mtx;
}

void COrthoDivider::divide(Mtx44& out, s32 x, s32 y) const {
    (void)out;
    (void)x;
    (void)y;
}

CaptureScreen::CaptureScreen(const JFWDisplay* display) : mpDisplay(display), field_0x4(0) {}

int CaptureScreen::getAlignedWidthBytes(int width) {
    return (width + 31) & ~31;
}

int CaptureScreen::getBmpBufferSize(int width, int height) {
    return getAlignedWidthBytes(width) * height;
}

void CaptureScreen::makeBmpFromEfb(void*, int, int, int, int, int, int) {}
void CaptureScreen::openBmp(int, int) {}
void CaptureScreen::closeBmp() {}
void CaptureScreen::saveBmp(void*, u32) {}
