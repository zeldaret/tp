#ifndef JAWENTRYSEVIEW_H
#define JAWENTRYSEVIEW_H

#include "JSystem/JAWExtSystem/JAWWindow.h"
#include "JSystem/JAudio2/JAISound.h"

class JAISe;
class JAWEntrySeViewBasic : public JAWWindow {
public:
    JAWEntrySeViewBasic();
    const char* getSeIDName(JAISoundID);

    virtual ~JAWEntrySeViewBasic();
    virtual void onDraw(JAWGraphContext*);
    virtual void onPadProc(const JUTGamePad&);
    virtual void onTrigA(const JUTGamePad&);
    virtual void onTrigB(const JUTGamePad&);
    virtual void onTrigX(const JUTGamePad&);
    virtual void onTrigY(const JUTGamePad&);
    virtual void onReleaseA(const JUTGamePad&);
    virtual void onKeyMenu(const JUTGamePad&);
    virtual void onKeyUp(const JUTGamePad&);
    virtual void onKeyDown(const JUTGamePad&);
    virtual void onKeyLeft(const JUTGamePad&);
    virtual void onKeyRight(const JUTGamePad&);
    virtual void onDrawAudibleInfo(JAWGraphContext*, JAISe*, long);
    virtual void onDrawAudibleDisp(JAWGraphContext*);

    static int cInfoLine;

    /* 0x3ED */ u8 field_0x3ed;
    /* 0x3EE */ u8 field_0x3ee;
    /* 0x3F0 */ int field_0x3f0;
    /* 0x3F4 */ int field_0x3f4;
    /* 0x3F8 */ int field_0x3f8;
};

#endif /* JAWENTRYSEVIEW_H */
