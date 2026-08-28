#include "dolphin/types.h"
#include "c/c_dylink.h"
#include "f_pc/f_pc_name.h"
#include "f_op/f_op_scene_mng.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "SSystem/SComponent/c_phase.h"

static BOOL cDyl_Initialized = FALSE;
static mDoDvdThd_callback_c* cDyl_DVD = nullptr;

static void* cDyl_InitCallback(void* param) {
    (void)param;
    cDyl_Initialized = TRUE;
    fopScnM_CreateReq(fpcNm_LOGO_SCENE_e, 0x7FFF, 0, 0);
    return nullptr;
}

void cDyl_InitAsync() {
    cDyl_DVD = mDoDvdThd_callback_c::create(cDyl_InitCallback, nullptr);
}

BOOL cDyl_InitAsyncIsDone() {
    if (cDyl_DVD == nullptr) {
        return TRUE;
    }

    if (cDyl_DVD->sync()) {
        cDyl_DVD->destroy();
        cDyl_DVD = nullptr;
        return TRUE;
    }

    return FALSE;
}

BOOL cDyl_IsLinked(s16 profName) {
    (void)profName;
    return TRUE;
}

int cDyl_LinkASync(s16 profName) {
    (void)profName;
    return cPhs_COMPLEATE_e;
}

BOOL cDyl_Unlink(s16 profName) {
    (void)profName;
    return TRUE;
}

BOOL cCc_Check() {
    return TRUE;
}

int cDylPhs::Link(request_of_phase_process_class* phase, s16 profName) {
    (void)profName;
    if (phase) {
        phase->id = cPhs_NEXT_e;
    }
    return cPhs_COMPLEATE_e;
}

int cDylPhs::Unlink(request_of_phase_process_class* phase, s16 profName) {
    (void)profName;
    if (phase) {
        phase->id = cPhs_INIT_e;
    }
    return TRUE;
}
