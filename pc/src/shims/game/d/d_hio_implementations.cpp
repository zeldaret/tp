/**
 * d_hio_implementations.cpp
 *
 * Provides genMessage() implementations for HIO classes when DEBUG is enabled.
 * Later these should be moved to their actual implementation files, especially once
 * DEBUG mode is decompilated more.
 */

#if DEBUG

#include "d/actor/d_a_e_bi.h"
#include "d/actor/d_a_e_bs.h"
#include "d/actor/d_a_e_bu.h"
#include "d/actor/d_a_e_bug.h"
#include "d/actor/d_a_e_dk.h"
#include "d/actor/d_a_e_gs.h"
#include "d/actor/d_a_e_is.h"
#include "d/actor/d_a_e_zh.h"
#include "d/actor/d_a_npc_cd.h"
#include "d/actor/d_a_npc_cd2.h"
#include "d/actor/d_a_npc_doc.h"
#include "d/actor/d_a_npc_gnd.h"
#include "d/actor/d_a_npc_grd.h"
#include "d/actor/d_a_npc_grr.h"
#include "d/actor/d_a_npc_grs.h"
#include "d/actor/d_a_npc_soldierA.h"
#include "d/actor/d_a_npc_soldierB.h"
#include "d/actor/d_a_npc_zanb.h"
#include "d/actor/d_a_obj_TvCdlst.h"
#include "d/actor/d_a_obj_barDesk.h"
#include "d/actor/d_a_obj_bmWindow.h"
#include "d/actor/d_a_obj_bubblePilar.h"
#include "d/actor/d_a_obj_fireWood.h"
#include "d/actor/d_a_obj_fireWood2.h"
#include "d/actor/d_a_obj_fw.h"
#include "d/actor/d_a_obj_glowSphere.h"
#include "d/actor/d_a_obj_goGate.h"
#include "d/actor/d_a_obj_gpTaru.h"
#include "d/actor/d_a_obj_groundwater.h"
#include "d/actor/d_a_obj_heavySw.h"
#include "d/actor/d_a_obj_hsTarget.h"
#include "d/actor/d_a_obj_kanban2.h"
#include "d/actor/d_a_obj_keyhole.h"
#include "d/actor/d_a_obj_kiPot.h"
#include "d/actor/d_a_obj_kwheel00.h"
#include "d/actor/d_a_obj_lv1Candle00.h"
#include "d/actor/d_a_obj_lv1Candle01.h"
#include "d/actor/d_a_obj_lv2Candle.h"
#include "d/actor/d_a_obj_lv4Gate.h"
#include "d/actor/d_a_obj_lv4HsTarget.h"
#include "d/actor/d_a_obj_lv4PoGate.h"
#include "d/actor/d_a_obj_lv4SlideWall.h"
#include "d/actor/d_a_obj_lv5FloorBoard.h"
#include "d/actor/d_a_obj_lv5IceWall.h"
#include "d/actor/d_a_obj_lv5SwIce.h"
#include "d/actor/d_a_obj_lv6Lblock.h"
#include "d/actor/d_a_obj_lv6TogeRoll.h"
#include "d/actor/d_a_obj_lv8Lift.h"
#include "d/actor/d_a_obj_lv8OptiLift.h"
#include "d/actor/d_a_obj_magLift.h"
#include "d/actor/d_a_obj_magLiftRot.h"
#include "d/actor/d_a_obj_onsenTaru.h"
#include "d/actor/d_a_obj_pillar.h"
#include "d/actor/d_a_obj_rfHole.h"
#include "d/actor/d_a_obj_rotBridge.h"
#include "d/actor/d_a_obj_rotTrap.h"
#include "d/actor/d_a_obj_saidan.h"
#include "d/actor/d_a_obj_so.h"
#include "d/actor/d_a_obj_stairBlock.h"
#include "d/actor/d_a_obj_sWallShutter.h"
#include "d/actor/d_a_obj_swpush2.h"
#include "d/actor/d_a_obj_timeFire.h"
#include "d/actor/d_a_obj_snowEffTag.h"
#include "d/actor/d_a_npc_kolin.h"
#include "d/actor/d_a_npc_kolinb.h"
#include "d/actor/d_a_obj_laundry_rope.h"
#include "d/d_event_debug.h"
#include "d/d_s_play.h"
#include "d/d_save_HIO.h"

// Event manager HIO implementations
void dEvM_HIO_c::genMessage(JORMContext*) {}
void dEvM_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}
void dEvM_play_HIO_c::genMessage(JORMContext*) {}
void dEvM_play_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}
void dEvM_reg_HIO_c::genMessage(JORMContext*) {}
void dEvM_reg_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}
void dEvM_bit_HIO_c::genMessage(JORMContext*) {}
void dEvM_bit_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}
void dEvM_root_bit_HIO_c::genMessage(JORMContext*) {}
void dEvM_root_reg_HIO_c::genMessage(JORMContext*) {}

// Scene play preset HIO implementations
void dScnPly_preset_HIO_c::genMessage(JORMContext*) {}
void dScnPly_preset_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

// Save bit HIO implementations
void dSvBit_HIO_c::genMessage(JORMContext*) {}

// Enemy HIO implementations
void daE_Bug_HIO_c::genMessage(JORMContext*) {}
void daE_DK_HIO_c::genMessage(JORMContext*) {}
void daE_GS_HIO_c::genMessage(JORMContext*) {}
void daE_IS_HIO_c::genMessage(JORMContext*) {}
void daE_ZH_HIO_c::genMessage(JORMContext*) {}

// NPC HIO implementations
void daNpcCd_HIO_c::genMessage(JORMContext*) {}
void daNpcCd_HIO_Child_c::genMessage(JORMContext*) {}
void daNpcCd_HIO_Jnt_c::genMessage(JORMContext*) {}
void daNpcCd2_HIO_c::genMessage(JORMContext*) {}
void daNpcCd2_HIO_Jnt_c::genMessage(JORMContext*) {}

daNpc_Doc_HIO_c::daNpc_Doc_HIO_c() {}
void daNpc_Doc_HIO_c::genMessage(JORMContext*) {}
void daNpc_Doc_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_Gnd_HIO_c::daNpc_Gnd_HIO_c() {}
void daNpc_Gnd_HIO_c::genMessage(JORMContext*) {}
void daNpc_Gnd_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_Grd_HIO_c::daNpc_Grd_HIO_c() {}
void daNpc_Grd_HIO_c::genMessage(JORMContext*) {}
void daNpc_Grd_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_grR_HIO_c::daNpc_grR_HIO_c() {}
void daNpc_grR_HIO_c::genMessage(JORMContext*) {}
void daNpc_grR_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_grS_HIO_c::daNpc_grS_HIO_c() {}
void daNpc_grS_HIO_c::genMessage(JORMContext*) {}

daNpc_SoldierA_HIO_c::daNpc_SoldierA_HIO_c() {}
void daNpc_SoldierA_HIO_c::genMessage(JORMContext*) {}
void daNpc_SoldierA_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_SoldierB_HIO_c::daNpc_SoldierB_HIO_c() {}
void daNpc_SoldierB_HIO_c::genMessage(JORMContext*) {}
void daNpc_SoldierB_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

daNpc_zanB_HIO_c::daNpc_zanB_HIO_c() {}
void daNpc_zanB_HIO_c::genMessage(JORMContext*) {}
void daNpc_zanB_HIO_c::listenPropertyEvent(const JORPropertyEvent*) {}

// Object HIO implementations
void daTvCdlst_HIO_c::genMessage(JORMContext*) {}
void daBarDesk_HIO_c::genMessage(JORMContext*) {}
void daBmWindow_HIO_c::genMessage(JORMContext*) {}
void daBubbPilar_HIO_c::genMessage(JORMContext*) {}
void daFireWood_HIO_c::genMessage(JORMContext*) {}
void daFireWood2_HIO_c::genMessage(JORMContext*) {}
void daObj_Fw_HIO_c::genMessage(JORMContext*) {}
void daGlwSph_HIO_c::genMessage(JORMContext*) {}
void daGoGate_HIO_c::genMessage(JORMContext*) {}
void daGpTaru_HIO_c::genMessage(JORMContext*) {}
void daGrdWater_HIO_c::genMessage(JORMContext*) {}
void daHeavySw_HIO_c::genMessage(JORMContext*) {}
void daHsTarget_HIO_c::genMessage(JORMContext*) {}
void daObj_Kanban2_HIO_c::genMessage(JORMContext*) {}
void daObj_Keyhole_HIO_c::genMessage(JORMContext*) {}
void daKiPot_HIO_c::genMessage(JORMContext*) {}
void daLv1Cdl00_HIO_c::genMessage(JORMContext*) {}
void daLv1Cdl01_HIO_c::genMessage(JORMContext*) {}
void daLv2Candle_HIO_c::genMessage(JORMContext*) {}
void daLv4Gate_HIO_c::genMessage(JORMContext*) {}
void daLv4HsTarget_HIO_c::genMessage(JORMContext*) {}
void daLv4PoGate_HIO_c::genMessage(JORMContext*) {}
void daSldWall_HIO_c::genMessage(JORMContext*) {}
void daFlorBoad_HIO_c::genMessage(JORMContext*) {}
void daIceWall_HIO_c::genMessage(JORMContext*) {}
void daLv5SwIce_HIO_c::genMessage(JORMContext*) {}
void daLv6Lblock_HIO_c::genMessage(JORMContext*) {}
void daTogeRoll_HIO_c::genMessage(JORMContext*) {}
void daL8Lift_HIO_c::genMessage(JORMContext*) {}
void daOptiLift_HIO_c::genMessage(JORMContext*) {}
void daMagLift_HIO_c::genMessage(JORMContext*) {}
void daMagLiftRot_HIO_c::genMessage(JORMContext*) {}
void daOnsTaru_HIO_c::genMessage(JORMContext*) {}
void daPillar_HIO_c::genMessage(JORMContext*) {}
void daRfHole_HIO_c::genMessage(JORMContext*) {}
void daRotBridge_HIO_c::genMessage(JORMContext*) {}
void daRotTrap_HIO_c::genMessage(JORMContext*) {}
void daSaidan_HIO_c::genMessage(JORMContext*) {}
void daObj_So_HIO_c::genMessage(JORMContext*) {}
void daStairBlock_HIO_c::genMessage(JORMContext*) {}
void daSwShutter_HIO_c::genMessage(JORMContext*) {}
void daTimeFire_HIO_c::genMessage(JORMContext*) {}
void daSnowEffTag_HIO_c::genMessage(JORMContext*) {}

daObjKWheel00_HIO_c::~daObjKWheel00_HIO_c() {}

// NPC test functions
int daNpc_Kolin_c::test(void*) { return 1; }
int daNpc_Kolinb_c::test(void*) { return 1; }

// Swpush2 Hio_c methods
void daObjSwpush2::Hio_c::genMessage(JORMContext*) {}
void daObjSwpush2::Hio_c::ct() {}
void daObjSwpush2::Hio_c::dt() {}

// LaundryRope static HIO
const daObjLndRope_Hio_c daObjLndRope_c::M_Hio = {};

#endif // DEBUG
