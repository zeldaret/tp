#ifndef JAWVOLUME_H
#define JAWVOLUME_H

#include "JSystem/JAWExtSystem/JAWWindow.h"

class JAWVolume : public JAWWindow {
public:
    JAWVolume(int, int);

    /* 0x3F0 */ f32 field_0x3f0;
    /* 0x3F4 */ f32 field_0x3f4;
    /* 0x3F8 */ f32 field_0x3f8;
    /* 0x3FC */ f32 field_0x3fc;
    /* 0x400 */ u8 field_0x400;
    /* 0x404 */ int field_0x404;
    /* 0x408 */ f32 field_0x408;
    /* 0x40C */ f32 field_0x40c;
    /* 0x410 */ f32 field_0x410;
    /* 0x414 */ f32 field_0x414;
    /* 0x418 */ int field_0x418;
    /* 0x41C */ int field_0x41c;
    /* 0x420 */ int field_0x420;
};

#endif /* JAWVOLUME_H */
