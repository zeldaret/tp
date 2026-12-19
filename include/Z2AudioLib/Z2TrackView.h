#ifndef Z2TRACKVIEW_H
#define Z2TRACKVIEW_H

#include "JSystem/JAWExtSystem/JAWWindow.h"
#include "JSystem/JAudio2/JASSoundParams.h"
#include "JSystem/JAudio2/JASTrack.h"
#include "JSystem/JAudio2/JAISeq.h"

class Z2TrackView : public JAWWindow {
public:
    enum DispMode {
        DISPMODE0
    };

    Z2TrackView(u8, DispMode);
    void setMute(int, int);
    JAISeq* getSeq(int);
    int getTrackCount(int);
    void onDrawParams(JAWGraphContext*, const JASTrack*, const JASSoundParams&);
    static int getChannelCount(const JASTrack*);

    virtual void onDraw(JAWGraphContext*);
    virtual void onPadProc(const JUTGamePad&);
    virtual void onTrigA(const JUTGamePad&);
    virtual void onTrigX(const JUTGamePad&);
    virtual void onTrigY(const JUTGamePad&);
    virtual void onTrigZ(const JUTGamePad&);
    virtual void onKeyUp(const JUTGamePad&);
    virtual void onKeyDown(const JUTGamePad&);
    virtual void onKeyLeft(const JUTGamePad&);
    virtual void onKeyRight(const JUTGamePad&);

    static const int MAX_CATEGORY = 8;

    /* 0x3F0 */ int m_playTrack;
    /* 0x3F4 */ int field_0x3f4;
    /* 0x3F8 */ int m_trackCount;
    /* 0x3FC */ u8 field_0x3fc[8][32];
    /* 0x4FC */ u8 m_dispMode;
};

#endif /* Z2TRACKVIEW_H */
