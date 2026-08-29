/**
 * d_game_debug_pc.cpp
 *
 * PC stub implementations for game debug features and HIO classes.
 */

#include <dolphin/types.h>

BOOL dComIfG_isSceneResetButton() {
    return FALSE;
}

#if DEBUG

#include "d/d_bg_s.h"
#include "d/d_debug_pad.h"
#include "d/d_event_debug.h"
#include "d/d_map.h"
#include "d/d_menu_dmap.h"
#include "d/d_menu_fmap_map.h"
#include "d/d_s_play.h"
#include "d/d_save_HIO.h"
#include "d/d_stage.h"

void* dStage_roomControl_c::mBgp[64];

dBgS_HIO::~dBgS_HIO() {}

dEvM_play_HIO_c::dEvM_play_HIO_c() {}
dEvM_reg_HIO_c::dEvM_reg_HIO_c() {}
dEvM_bit_HIO_c::dEvM_bit_HIO_c() {}
dEvM_HIO_c::dEvM_HIO_c() {}

dScnPly_preset_HIO_c::dScnPly_preset_HIO_c() {}
void dScnPly_preset_HIO_c::exePreset() {}

bool dDebugPad_c::Enable(s32) {
    return false;
}

bool dDebugPad_c::Trigger() {
    return false;
}

bool dEvM_HIO_c::setDebugCameraData(void*) {
    return false;
}

const u8 dMap_HIO_c::l_listData[] = {0};
const void* dMfm_HIO_prm_res_dst_s::m_res = NULL;

dMfm_HIO_c* dMfm_HIO_c::mMySelfPointer = NULL;
dMpath_HIO_n::list_s dMfm_HIO_c::l_list = {NULL, 0};
dMenu_FmapMap_c* dMenu_FmapMap_c::mMySelfPointer = NULL;
dMdm_HIO_c* dMdm_HIO_c::mMySelfPointer = NULL;

void dKydb_dungeonlight_draw() {}
void dKydb_HIO_debug_Wind() {}
void dKydb_efplight_monitor() {}
void dKydb_plight_monitor() {}
void dKydb_winddisp_draw() {}
void dKydb_HIO_winddebug_draw() {}
void dKydb_color_HIO_update() {}
void dKydb_HIO_debug_draw() {}
void dKydb_HIO_debug_TVdsp(f32, f32, int, int, u16) {}
void dKydb_HIO_kcolor_debug(u8*, u8*, u8*, u8*) {}
void dKydb_HIO_vrbox_debug(u8*, u8*, u8*, u8*) {}
void dKydb_timedisp() {}
void dKydb_vrbox_HIO_update() {}

#endif // DEBUG
