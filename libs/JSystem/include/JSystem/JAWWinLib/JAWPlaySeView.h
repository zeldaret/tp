#ifndef JAWPLAYSEVIEW_H
#define JAWPLAYSEVIEW_H

#include "JSystem/JAWExtSystem/JAWWindow.h"
#include "JSystem/JAudio2/JAISound.h"

class JAWPlaySeViewBasic : public JAWWindow {
public:
    JAWPlaySeViewBasic();

    const char* getSeIDName(JAISoundID);

    /* 0x3ED */ u8 field_0x3ed;
    /* 0x3EE */ u8 field_0x3ee;
    /* 0x3F0 */ int field_0x3f0[16];
    /* 0x430 */ int field_0x430;
    /* 0x434 */ int field_0x434;
};

#endif /* JAWPLAYSEVIEW_H */
