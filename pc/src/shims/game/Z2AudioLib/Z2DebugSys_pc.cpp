/**
 * Z2DebugSys_pc.cpp
 *
 * PC stub implementations for Z2AudioLib debug systems.
 * These are development-only audio debugging tools from the GameCube/Wii version.
 */

#include <dolphin/types.h>
#include "JSystem/JAudio2/JASGadget.h"
#include "JSystem/JAudio2/JAISound.h"
#include "JSystem/JAudio2/JAISeqDataMgr.h"
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4312)
#endif
#include "Z2AudioCS/Z2AudioCS.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include "Z2AudioLib/Z2Audience.h"

class Z2DebugSys;

// JAW debug window stubs
class JAWSysMemView {
public:
    JAWSysMemView();
};

JAWSysMemView::JAWSysMemView() {}

class JAWBankView {
public:
    JAWBankView();
};

JAWBankView::JAWBankView() {}

class JAWChView {
public:
    JAWChView();
};

JAWChView::JAWChView() {}

class Z2TrackView {
public:
    enum DispMode {};
    Z2TrackView(unsigned char, Z2TrackView::DispMode);
};

Z2TrackView::Z2TrackView(unsigned char, Z2TrackView::DispMode) {}

class JAWReportView {
public:
    JAWReportView();
};

JAWReportView::JAWReportView() {}

class JAWHioBankEdit {
public:
    JAWHioBankEdit();
};

JAWHioBankEdit::JAWHioBankEdit() {}

class JAWVolume {
public:
    JAWVolume(int, int);
};

JAWVolume::JAWVolume(int, int) {}

class JAWPlayerChView {
public:
    JAWPlayerChView();
};

JAWPlayerChView::JAWPlayerChView() {}

class JAWHioReceiver {
public:
    JAWHioReceiver();

    class TSeqList {
    public:
        bool getSeqData(JAISoundID, JAISeqData*) const;
    };
};

JAWHioReceiver::JAWHioReceiver() {}
bool JAWHioReceiver::TSeqList::getSeqData(JAISoundID, JAISeqData*) const { return false; }

class JAWEntrySeViewBasic {
public:
    JAWEntrySeViewBasic();
};

JAWEntrySeViewBasic::JAWEntrySeViewBasic() {}

class JAWPlaySeViewBasic {
public:
    JAWPlaySeViewBasic();
};

JAWPlaySeViewBasic::JAWPlaySeViewBasic() {}

// Z2WaveArcLoader stub (excluded in game.cmake line 75)
class Z2WaveArcLoader {
public:
    Z2WaveArcLoader();
};

Z2WaveArcLoader::Z2WaveArcLoader() {}

// Z2AudioCS stubs
const char* Z2AudioCS::getName(s32) { return ""; }
SpkSoundHandle* Z2AudioCS::start(s32, s32) { return NULL; }
void Z2AudioCS::stop(s32) {}
SpkSoundHandle* Z2AudioCS::startLevel(s32, s32) { return NULL; }
s32 Z2AudioCS::getNumOfSound() { return 0; }

// Z2SpotMic stub
void Z2SpotMic::calcPriorityFactor() {}

// JASGlobalInstance template specialization for Z2DebugSys
template<> Z2DebugSys* JASGlobalInstance<Z2DebugSys>::sInstance = nullptr;

// JGadget_outMessage stubs
class JGadget_outMessage {
public:
    JGadget_outMessage& operator<<(unsigned short);
};

JGadget_outMessage& JGadget_outMessage::operator<<(unsigned short) { return *this; }
