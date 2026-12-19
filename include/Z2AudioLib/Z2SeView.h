#ifndef Z2SEVIEW_H
#define Z2SEVIEW_H

#include "JSystem/JAWWinLib/JAWEntrySeView.h"
#include "JSystem/JAWWinLib/JAWPlaySeView.h"

class Z2EntrySeView : public JAWEntrySeViewBasic {
public:
    Z2EntrySeView() {}

    virtual ~Z2EntrySeView() {}
    virtual void onDraw(JAWGraphContext*);
    virtual void onTrigA(const JUTGamePad&);
    virtual void onDrawAudibleInfo(JAWGraphContext*, JAISe*, long);
    virtual void onDrawAudibleDisp(JAWGraphContext*);
};

class Z2PlaySeView : public JAWPlaySeViewBasic {
public:
    Z2PlaySeView() {}

    virtual ~Z2PlaySeView() {}
    virtual void onTrigA(const JUTGamePad&);
    virtual void onDrawAudibleDisp(JAWGraphContext*);
    virtual void onDrawAudiblePosInfo(JAWGraphContext*, JAISe*, long, u32);
    virtual void onDrawAudibleParamInfo(JAWGraphContext*, JAISe*, long, u32);
};

#endif /* Z2SEVIEW_H */
