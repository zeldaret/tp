#include "CaptureScreen.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "global.h"

const u8 CaptureScreen::cBmpHeader[] = {
    0x42, 0x4d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00,
    0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc4, 0x0e, 0x00, 0x00,
    0xc4, 0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

CaptureScreen::CaptureScreen(const JFWDisplay* pDisplay) {
    mpDisplay = pDisplay;
    mFile = NULL;
}

int CaptureScreen::getAlignedWidthBytes(int param_0) {
    return ROUND((param_0 * 4) - param_0, 4);
}

int CaptureScreen::getBmpBufferSize(int param_0, int param_1) {
    return param_1 * getAlignedWidthBytes(param_0) + sizeof(cBmpHeader);
}

// NONMATCHING
int CaptureScreen::makeBmpFromEfb(void* buffer, int width, int height, int param_3, int param_4, int param_5, int param_6) {
    u8* ptr = (u8*)buffer;
    int aligned_width = getAlignedWidthBytes(width);
    int sp18 = aligned_width - (width * 3);

    u8* var_r26 = ptr + param_3 * 3;
    u8* var_r25 = ptr + width * 3;

    int var_r29 = param_4 + param_6;
    var_r29--;

    while (var_r29 >= param_4) {
        ptr = var_r26;
        for (u16 i = 0; i < param_5; i++) {
            u32 color;
            GXPeekARGB(i, var_r29, &color);
            *ptr++ = color & 0xFF;
            *ptr++ = (color & 0xFF00) >> 8;
            *ptr++ = (color & 0xFF0000) >> 16;
        }

        ptr = var_r25;
        for (u32 i = 0; i < sp18; i++) {
            *ptr++ = 0;
        }

        var_r26 += aligned_width;
        var_r25 += aligned_width;
        var_r29--;
    }

    return (int)ptr - width;
}

namespace {
inline void write4byte(u32 word, u8* bytes) {
    bytes[0] = word & 0xFF;
    bytes[1] = (word & 0xFF00) >> 8;
    bytes[2] = (word & 0xFF0000) >> 16;
    bytes[3] = (word & 0xFF000000) >> 24;
}
}

int CaptureScreen::openBmp(int width, int height) {
    OSCalendarTime ctime; 
    OSTicksToCalendarTime(OSGetTime(), &ctime);

    char filename[0x40];
    *filename = 0;
    snprintf(filename, sizeof(filename), "%04d%02d%02d_%02d%02d%02d.bmp",
             ctime.year,
             ctime.mon + 1,
             ctime.mday,
             ctime.hour,
             ctime.min,
             ctime.sec);

    JUT_ASSERT(159, mFile == NULL);

    mFile = new JORFile();
    if (mFile == NULL)
        return 0;

    if (!mFile->open(6, "bmpファイル(*.bmp)\0*.bmp\0", "bmp", "NULL", filename)) {
        closeBmp();
        return 0;
    }

    int aligned_width = getAlignedWidthBytes(width);
    int var_r25 = aligned_width - (width * 3);
    write4byte(getBmpBufferSize(width, height), (u8*)&cBmpHeader[2]);
    write4byte(width, (u8*)&cBmpHeader[18]);
    write4byte(height, (u8*)&cBmpHeader[22]);
    write4byte(aligned_width * height, (u8*)&cBmpHeader[34]);

    mFile->writeData(cBmpHeader, sizeof(cBmpHeader));
    return 1;
}

void CaptureScreen::closeBmp() {
    if (mFile != NULL) {
        mFile->close();
        delete mFile;
        mFile = NULL;
    }
}

void CaptureScreen::saveBmp(void* buffer, u32 size) {
    if (mFile != NULL) {
        mFile->writeData(buffer, size);
    }
}

void mtxFrustum(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f) {
    if (t == b || l == r || n == f) {
        OS_REPORT("[エラー] 無効な引数 CMatrix::frustum()\n");
        return;
    }

    m[0][0] = (2 * n) / (r - l);
    m[0][1] = 0;
    m[0][2] = (r + l) / (r - l);
    m[0][3] = 0;

    m[1][0] = 0;
    m[1][1] = (2 * n) / (t - b);
    m[1][2] = (t + b) / (t - b);
    m[1][3] = 0;

    m[2][0] = 0;
    m[2][1] = 0;
    m[2][2] = -n / (f - n);
    m[2][3] = -(f * n) / (f - n);

    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = -1;
    m[3][3] = 0;
}

void mtxOrthographic(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f) {
    f32 tmp;

    if (t == b || l == r || n == f) {
        OS_REPORT("[エラー] 無効な引数 CMatrix::orthographic()\n");
        return;
    }

    m[0][0] = 2 / (r - l);
    m[0][1] = 0;
    m[0][2] = 0;
    m[0][3] = -(r + l) / (r - l);

    m[1][0] = 0;
    m[1][1] = 2 / (t - b);
    m[1][2] = 0;
    m[1][3] = -(t + b) / (t - b);

    m[2][0] = 0;
    m[2][1] = 0;
    m[2][2] = -1 / (f - n);
    m[2][3] = -f / (f - n);

    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
    m[3][3] = 1;
}

f32 CProjectionDivider::calcDivRatioH(s32 param_0) const {
    f32 var_f31 = field_0x18;
    f32 var_f30 = param_0;
    return (field_0xc * (var_f30 / var_f31)) + (field_0x8 * ((var_f31 - var_f30) / var_f31));
}

f32 CProjectionDivider::calcDivRatioV(s32 param_0) const {
    f32 var_f31 = field_0x1c;
    f32 var_f30 = param_0;
    return (field_0x4 * (var_f30 / var_f31)) + (field_0x0 * ((var_f31 - var_f30) / var_f31));
}

CPerspDivider::CPerspDivider(const Mtx44& m, s32 param_1, s32 param_2)
    : CProjectionDivider(param_1, param_2)
{
    f32 var_f31 = m[0][0];
    f32 var_f30 = m[0][2];
    f32 var_f29 = m[1][1];
    f32 var_f28 = m[1][2];
    f32 var_f27 = m[2][2];
    f32 var_f26 = m[2][3];

    field_0x10 = var_f26 / (var_f27 - 1.0f);
    field_0x14 = var_f26 / var_f27;
    field_0x0 = (field_0x10 * (var_f28 + 1.0f)) / var_f29;
    field_0x4 = (field_0x10 * (var_f28 - 1.0f)) / var_f29;
    field_0x8 = (field_0x10 * (var_f30 - 1.0f)) / var_f31;
    field_0xc = (field_0x10 * (var_f30 + 1.0f)) / var_f31;
}

void CPerspDivider::divide(Mtx44& m, s32 param_1, s32 param_2) const {
    f32 t = calcDivRatioV(param_2);
    f32 b = calcDivRatioV(param_2 + 1);
    f32 l = calcDivRatioH(param_1);
    f32 r = calcDivRatioH(param_1 + 1);

    mtxFrustum(m, t, b, l, r, field_0x10, field_0x14);
}

COrthoDivider::COrthoDivider(const Mtx44& m, s32 param_1, s32 param_2)
    : CProjectionDivider(param_1, param_2)
{
    f32 var_f31 = m[0][0];
    f32 var_f30 = m[0][3];
    f32 var_f29 = m[1][1];
    f32 var_f28 = m[1][3];
    f32 var_f27 = m[2][2];
    f32 var_f26 = m[2][3];

    field_0x0 = (1.0f - var_f28) / var_f29;
    field_0x4 = (-1.0f - var_f28) / var_f29;
    field_0x8 = (-1.0f - var_f30) / var_f31;
    field_0xc = (1.0f - var_f30) / var_f31;
    field_0x10 = (var_f26 + 1.0f) / var_f27;
    field_0x14 = var_f26 / var_f27;
}

void COrthoDivider::divide(Mtx44& m, s32 param_1, s32 param_2) const {
    f32 t = calcDivRatioV(param_2);
    f32 b = calcDivRatioV(param_2 + 1);
    f32 l = calcDivRatioH(param_1);
    f32 r = calcDivRatioH(param_1 + 1);

    mtxOrthographic(m, t, b, l, r, field_0x10, field_0x14);
}
