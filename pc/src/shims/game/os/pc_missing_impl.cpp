#include "d/actor/d_a_alink.h"
#include "dolphin/types.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVerify.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os/OSError.h"
#include "dolphin/dsp.h"
#include "SSystem/SComponent/c_xyz.h"

#include "d/d_msg_object.h"
#include "d/d_debug_viewer.h"
#include "DynamicLink.h"

#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JSupport/JSUMemoryStream.h"
#include "JSystem/JHostIO/JHIhioASync.h"
#include "JSystem/JHostIO/JOREntry.h"
#include "JSystem/JHostIO/JHICommonMem.h"
#include "JSystem/JUtility/JUTResFont.h"

#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

void dMsgObject_c::setWord(const char* word) {
    dMsgObject_c* obj = dMsgObject_getMsgObjectClass();
    if (obj != nullptr && word != nullptr) {
        obj->setWordLocal(word);
    }
}

void dMsgObject_c::setSelectWord(int idx, const char* word) {
    dMsgObject_c* obj = dMsgObject_getMsgObjectClass();
    if (obj != nullptr && word != nullptr && idx >= 0 && idx < 3) {
        obj->setSelectWordLocal(idx, word);
    }
}

JKRHeap* JKRHeap::sRootHeap2 = nullptr;

u8 const JUTResFONT_Ascfont_fix16[1] = {0};

void stripFloat(float) {}
void stripDouble(double) {}
int getStripInt() { return 0; }
void F(float*) {}

void dDbVw_drawCube8p(int, cXyz*, const GXColor&) {}
void dDbVw_drawCube(int, cXyz&, cXyz&, csXyz&, const GXColor&) {}
void dDbVw_drawLine(int, cXyz&, cXyz&, const GXColor&, u8, u8) {}
void dDbVw_drawCircle(int, cXyz&, f32, const GXColor&, u8, u8) {}
void dDbVw_drawSphere(int, cXyz&, f32, const GXColor&, u8) {}

void DynamicModuleControlBase::dump() {}

s32 JSUMemoryOutputStream::seek(s32 pos, JSUStreamSeekFrom seekFrom) {
    return seekPos(pos, seekFrom);
}

s32 JSUMemoryOutputStream::getAvailable() const {
    return getLength() - getPosition();
}

template<>
JHIComPortManager<JHICmnMem>* JHIComPortManager<JHICmnMem>::instance = nullptr;

u32 JHIEventLoop() {
    return 0;
}

int Dsp_Running_Check() {
    return 0;
}

void Dsp_Running_Start() {}

void DSPAddPriorTask(STRUCT_DSP_TASK*) {}

void DsyncFrame2(u32, u32, u32) {}

extern "C" {

void GXSetVerifyLevel(GXWarningLevel) {}

GXVerifyCallback GXSetVerifyCallback(GXVerifyCallback) {
    return NULL;
}

u32 __OSFpscrEnableBits;

u32 OSGetStackPointer() {
    return 0;
}

void OSFillFPUContext(OSContext*) {}

} // extern "C"

#if DEBUG
// Debug print configuration variables (stub implementations for PC). 
// Defined in m_Do_printf which isn't compiled (excluded in game.cmake)
u8 print_highPriority = 0;
u8 print_threadID = 0;
u8 print_callerPC = 0;
u8 print_callerPCLevel = 3;
u8 g_printOtherHeapDebug = 0;
#endif

#if DEBUG
// l_HIO_before stub - used by d_a_alink HIO debug data
daAlinkHIO_data_c* l_HIO_before = nullptr;
#endif
