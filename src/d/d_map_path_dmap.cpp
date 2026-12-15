/**
 * d_map_path_dmap.cpp
 *
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_map_path_dmap.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_map_path.h"
#include "d/d_meter_HIO.h"
#include "JSystem/JHostIO/JORFile.h"
#include "float.h"

#if DEBUG
class dMapInfo_HIO_c : public JORReflexible {
public:
    dMapInfo_HIO_c();
    virtual ~dMapInfo_HIO_c();

    void listenPropertyEvent(const JORPropertyEvent*);
    void genMessage(JORMContext*);

    void setAllVisitedRoom(bool);

    static dMapInfo_HIO_c* mMySelfPointer;

    /* 0x04 */ s8 id;
    /* 0x05 */ s8 unk_0x5[0xC - 0x5];
    /* 0x0C */ u8 is_compass_test;
    /* 0x0D */ u8 is_obtain_compass;
    /* 0x0E */ u8 is_map_test;
    /* 0x0F */ u8 is_obtain_map;
    /* 0x10 */ u8 is_apply_to_all;
};

dMapInfo_HIO_c g_mapInfo_HIO;

dMapInfo_HIO_c::~dMapInfo_HIO_c() {}

dMapInfo_HIO_c::dMapInfo_HIO_c() {
    mMySelfPointer = this;
    is_compass_test = FALSE;
    is_obtain_compass = TRUE;
    is_map_test = FALSE;
    is_obtain_map = TRUE;
    is_apply_to_all = TRUE;
}

void dMapInfo_HIO_c::genMessage(JORMContext* mctx) {
    mctx->genLabel("", 0);
    // "*Map Adjustment Items* (Permanent)  SRD in-charge: Shigeki Yoshida"
    mctx->genLabel("※マップ用調整項目※(常駐)　担当SRD吉田茂樹", 0);

    mctx->genLabel("", 0);
    mctx->genLabel("■マップテスト用 ダンジョン毎アイテムフラグチェック関係■", 0);
    mctx->genLabel("・コンパス", 0);
    mctx->genCheckBox("コンパステストスイッチ　ONで↓を有効", &is_compass_test, 1);
    mctx->genCheckBox("コンパス取得スイッチ ONで取得", &is_obtain_compass, 1);
    mctx->genLabel("・マップ", 0);
    mctx->genCheckBox("マップテストスイッチ　ONで↓を有効", &is_map_test, 1);
    mctx->genCheckBox("マップ取得スイッチ ONで取得", &is_obtain_map, 1);
    mctx->genLabel("■部屋来訪ビット コントロール■", 0);
    mctx->genLabel(" 状態の結果はターミナルへ表示", 0);
    mctx->genCheckBox("←チェックの時来訪　↓で全部屋に対して変更", &is_apply_to_all, 1);
    mctx->genButton("変更実行", 0x4000001);
    mctx->genButton("状態表示 O訪問 X非訪問", 0x4000002);
    mctx->genLabel("■いろいろデバック用ターミナル出力■", 0);
    mctx->genButton("アイコンリスト", 0x4000003);
    mctx->genButton("マップ用部屋情報 fileList2", 0x4000004);
    mctx->genButton("その他", 0x4000005);
    mctx->genButton("ドアリスト", 0x4000006);
    mctx->genButton("部屋最高階フロア最低階フロア", 0x4000007);
    mctx->genButton("部屋サイズ", 0x4000008);
    mctx->genButton("部屋ポインタ", 0x4000009);
    mctx->genButton("到達部屋", 0x400000b);
    mctx->genLabel("----------------------------------------", 0);
}

void dMapInfo_HIO_c::setAllVisitedRoom(bool i_setOn) {
    for (int i = 0; i < 64; i++) {
        if (i_setOn)
            dComIfGs_onVisitedRoom(i);
        else
            dComIfGs_offVisitedRoom(i);
    }
}

void dMapInfo_HIO_c::listenPropertyEvent(const JORPropertyEvent* event) {
    JORReflexible::listenPropertyEvent(event);
    JORFile file;
    switch(reinterpret_cast<u32>(event->id)) {
    case 0x4000001:
        setAllVisitedRoom(g_mapInfo_HIO.is_apply_to_all);
        break;
    case 0x4000002:
        for (int i = 0; i < 64; i++) {
            if (dComIfGs_isVisitedRoom(i)) {
                OS_REPORT("O");
            } else {
                OS_REPORT("X");
            }
        }

        OS_REPORT("\n");
        break;
    case 0x4000003:
        OS_REPORT("Player x<%10.3f>z<%10.3f> RoomNo<%d> Ypos<%10.3f>\n",
                  daPy_getPlayerActorClass()->current.pos.x,
                  daPy_getPlayerActorClass()->current.pos.z,
                  dComIfGp_roomControl_getStayNo(),
                  daPy_getPlayerActorClass()->getYPos());

        for (int i = 0; i < dTres_c::TYPE_GROUP_ENUM_NUMBER; i++) {
            dTres_c::typeGroupData_c* groupData = dTres_c::getFirstData(i);
            int j = 0;
            for (; groupData != NULL; groupData = dTres_c::getNextData(groupData)) {
                OS_REPORT("<%02d> mRoomNo<%2d> No<%3d> Open<%1d> Draw<%1d> FloorNo<%3d> mSwBit<%3d> mArg1<%3d>mArg2<%3d> <%10.3f><%10.3f>rY<%4d>mType<%2d><%s>\n",
                          j,
                          groupData->getRoomNo(),
                          groupData->getNo(),
                          groupData->getNo() >= 0 && groupData->getNo() < 64 ? dComIfGs_isTbox(groupData->getNo()) : false,
                          dTres_c::chkStatus(groupData->getConstDataPointer(), 1),
                          dMapInfo_c::calcFloorNo(groupData->getPos()->y),
                          groupData->getSwBit(),
                          groupData->getArg1(),
                          groupData->getArg2(),
                          groupData->getPos()->x,
                          groupData->getPos()->z,
                          groupData->getAngleY(),
                          i,
                          dTres_c::getTresTypeGroupString(i));
                j++;
            }
        }
        break;
    case 0x4000004:
        OS_REPORT("Player x<%10.3f>z<%10.3f> RoomNo<%d> Ypos<%10.3f> FloorNo<%d>\n",
                  daPy_getPlayerActorClass()->current.pos.x,
                  daPy_getPlayerActorClass()->current.pos.z,
                  dComIfGp_roomControl_getStayNo(),
                  daPy_getPlayerActorClass()->getYPos(),
                  dMapInfo_c::calcFloorNo(daPy_getPlayerActorClass()->getYPos(), false));
        
        for (int i = 0; i < 64; i++) {
            dStage_FileList2_dt_c* filelist = dStage_roomControl_c::getFileList2(i);
            if (filelist != NULL) {
                OS_REPORT("room<%2d>", i);

                f32 x = filelist->field_0x14;
                f32 z = filelist->field_0x18;

                OS_REPORT("x<%11.3f>z<%11.3f>lx<%11.3f>rx<%11.3f>iz<%11.3f>fz<%11.3f>",
                          x,
                          z,
                          filelist->mLeftRmX,
                          filelist->mRightRmX,
                          filelist->mInnerRmZ,
                          filelist->mFrontRmZ);
                OS_REPORT("\n");
            }
        }

        OS_REPORT("minX<%11.3f>minZ<%11.3f>maxX<%11.3f>maxZ<%11.3f>\n", dMpath_c::getMinX(), dMpath_c::getMinZ(), dMpath_c::getMaxX(), dMpath_c::getMaxZ());
        OS_REPORT("CenterX<%11.3f>CenterZ<%11.3f>\n", dMpath_c::getCenterX(), dMpath_c::getCenterZ());
        OS_REPORT("SizeX<%11.3f>SizeZ<%11.3f>\n", dMpath_c::getSizeX(), dMpath_c::getSizeZ());
        break;
    case 0x4000005:
        OS_REPORT("StageName<%s>\n", dComIfGp_getStartStageName());
        OS_REPORT("GetSTType<%d>\n", dStage_stagInfo_GetSTType(dComIfGp_getStage()->getStagInfo()));
        OS_REPORT("GetUpButton<%d>\n", dStage_stagInfo_GetUpButton(dComIfGp_getStage()->getStagInfo()));
        OS_REPORT("ChkMiniMap<%d> 1=ON\n", dStage_stagInfo_ChkMiniMap(dComIfGp_getStage()->getStagInfo()));
        break;
    case 0x4000006: {
        dStage_KeepDoorInfo* door = dStage_GetKeepDoorInfo();
        stage_tgsc_data_class* data = door->mDrTgData;

        OS_REPORT("******部屋切り替えドア\n");

        OS_REPORT("Player x<%10.3f>z<%10.3f> RoomNo<%d> Ypos<%10.3f> FloorNo<%d>\n",
                  daPy_getPlayerActorClass()->current.pos.x,
                  daPy_getPlayerActorClass()->current.pos.z,
                  dComIfGp_roomControl_getStayNo(),
                  daPy_getPlayerActorClass()->getYPos(),
                  dMapInfo_c::calcFloorNo(daPy_getPlayerActorClass()->getYPos(), false));
        
        OS_REPORT("door->m_door<%d>\n", door->mNum);

        for (int i = 0; i < door->mNum; i++, data++) {
            s8 f = (data->base.parameters >> 13) & 0x3F;
            s8 b = (data->base.parameters >> 19) & 0x3F;
            s8 op1 = (data->base.parameters >> 8) & 0x3;
            s8 op2 = (data->base.parameters >> 10) & 0x7;
            s8 arg = data->base.parameters & 0xF;

            OS_REPORT("[%3d]pos x<%10.3f> z<%10.3f> y<%10.3f> FloorNo<%2d> F<%3d> B<%3d> op1<%1d> op2<%1d>prm<%08x>angle.sx<%d>name<%8s>\n",
                      i,
                      data->base.position.x,
                      data->base.position.z,
                      data->base.position.y,
                      dMapInfo_c::calcFloorNo(data->base.position.y, false),
                      f,
                      b,
                      op1,
                      op2,
                      data->base.parameters,
                      data->base.angle.x,
                      data->name
                    );
        }

        door = dStage_GetRoomKeepDoorInfo();
        data = door->mDrTgData;

        OS_REPORT("******シーン切り替えドア\n");

        OS_REPORT("Player x<%10.3f>z<%10.3f> RoomNo<%d> Ypos<%10.3f> FloorNo<%d>\n",
                  daPy_getPlayerActorClass()->current.pos.x,
                  daPy_getPlayerActorClass()->current.pos.z,
                  dComIfGp_roomControl_getStayNo(),
                  daPy_getPlayerActorClass()->getYPos(),
                  dMapInfo_c::calcFloorNo(daPy_getPlayerActorClass()->getYPos(), false));
        
        OS_REPORT("door->m_door<%d>\n", door->mNum);

        for (int i = 0; i < door->mNum; i++, data++) {
            s8 f = (data->base.parameters >> 13) & 0x3F;
            s8 b = (data->base.parameters >> 19) & 0x3F;
            s8 op1 = (data->base.parameters >> 8) & 0x3;
            s8 op2 = (data->base.parameters >> 10) & 0x7;
            s8 arg = data->base.parameters & 0xF;

            OS_REPORT("[%3d]arg<%3d>pos x<%10.3f> z<%10.3f> y<%10.3f> FloorNo<%2d> F<%3d> B<%3d> op1<%1d> op2<%1d>prm<%08x>name<%8s>\n",
                      i,
                      data->base.parameters & 0xF,
                      data->base.position.x,
                      data->base.position.z,
                      data->base.position.y,
                      dMapInfo_c::calcFloorNo(data->base.position.y, false),
                      f,
                      b,
                      op1,
                      op2,
                      data->base.parameters,
                      data->name
                    );
        }
        break;
    }
    case 0x4000007:
        OS_REPORT("******部屋階層 最高 最低\n");
        for (int i = 0; i < 64; i++) {
            dStage_FileList2_dt_c* filelist = dStage_roomControl_c::getFileList2(i);
            if (filelist != NULL) {
                OS_REPORT("<%02d><%010p>", i, filelist);
                s8 min = dStage_FileList2_dt_GetMinFloorNo(filelist);
                s8 max = dStage_FileList2_dt_GetMaxFloorNo(filelist);
                OS_REPORT("min<%3d> max<%3d>", min, max);
                OS_REPORT("\n");
            }
        }
        break;
    case 0x4000008:
        OS_REPORT("各クラスサイズ\n");
        OS_REPORT("pos_c<%d>\n", 8);
        OS_REPORT("line_c<%d>\n", sizeof(dDrawPath_c::line_class));
        OS_REPORT("poly_c<%d>\n", sizeof(dDrawPath_c::poly_class));
        OS_REPORT("group_c<%d>\n", sizeof(dDrawPath_c::group_class));
        OS_REPORT("floor_c<%d>\n", sizeof(dDrawPath_c::floor_class));
        OS_REPORT("room_c<%d>\n", sizeof(dDrawPath_c::room_class));
        break;
    case 0x4000009: {
        bool sp24 = true;
        const dDrawPath_c::room_class* room_ptr = NULL;
        for (u8 layer = 0; layer < 2; layer++) {
            OS_REPORT("Layer<%d>(0=NORAL)(1=COMMON)\n", layer);
            for (s8 room = 0; room < 64; room++) {
                room_ptr = dMpath_c::getRoomPointerConst(layer, room);
                if (room_ptr != NULL) {
                    if (!sp24) {
                        OS_REPORT("\n");
                        sp24 = true;
                    }

                    OS_REPORT("[%d][%2d][%010p]\n", layer, room, room_ptr);
                } else {
                    OS_REPORT("[%2d]", room);
                    sp24 = false;
                }
            }

            if (!sp24) {
                OS_REPORT("\n");
                sp24 = true;
            }
        }    
        break;
    }
    case 0x400000B:
        for (int i = 0; i < 64; i++) {
            int sp48 = 0;
            for (int j = 0; j < 64; j++) {
                if (dComIfGs_isSaveVisitedRoom(i, j)) {
                    if (sp48 == 0) {
                        OS_REPORT("<%02d>::", i);
                    }

                    OS_REPORT("[%02d]", j);
                    sp48++;
                }
            }

            if (sp48 > 0) {
                OS_REPORT("\n");
            }
        }
        break;
    }
}
#endif

bool dMapInfo_n::chkGetCompass() {
    bool rt = dComIfGs_isDungeonItemCompass() ? true : false;

    #if DEBUG
    if (g_mapInfo_HIO.is_compass_test) {
        rt = g_mapInfo_HIO.is_obtain_compass;
    }
    #endif

    return rt;
}

bool dMapInfo_n::chkGetMap() {
    bool rt = dComIfGs_isDungeonItemMap() ? true : false;

    #if DEBUG
    if (g_mapInfo_HIO.is_map_test) {
        rt = g_mapInfo_HIO.is_obtain_map;
    }
    #endif

    return rt;
}

bool dMapInfo_n::isVisitedRoom(int i_roomNo) {
    return g_fmapHIO.mAllRegionsUnlocked || dComIfGs_isVisitedRoom(i_roomNo);
}

void dMapInfo_n::correctionOriginPos(s8 i_roomNo, Vec* pos_p) {
    dStage_FileList2_dt_c* filelist = dStage_roomControl_c::getFileList2(i_roomNo);

    JUT_ASSERT(646, pos_p != NULL);
    if (pos_p != NULL) {
        rotAngle(filelist, pos_p);
        offsetPlus(filelist, pos_p);
    }
}

void dMapInfo_n::offsetPlus(dStage_FileList2_dt_c const* filelist, Vec* pos_p) {
    if (filelist == NULL) {
        return;
    }

    pos_p->x += filelist->field_0x14;
    pos_p->z += filelist->field_0x18;
}

void dMapInfo_n::rotAngle(dStage_FileList2_dt_c const* filelist, Vec* pos_p) {
    s16 rot = 0;
    if (filelist != NULL) {
        rot = filelist->field_0x1c;
    }

    mDoMtx_stack_c::YrotS(rot);

    Vec mult;
    mDoMtx_stack_c::multVec(pos_p, &mult);

    pos_p->x = mult.x;
    pos_p->y = mult.y;
    pos_p->z = mult.z;
}

Vec dMapInfo_n::getMapPlayerPos() {
    Vec pos;
    daPy_py_c* player = daPy_getPlayerActorClass();
    JUT_ASSERT(733, player != NULL);

    if (player != NULL) {
        pos.x = player->current.pos.x;
        pos.y = player->getYPos();
        pos.z = player->current.pos.z;
    } else {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
    }

    int roomNo = dComIfGp_roomControl_getStayNo();
    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(roomNo);
    JUT_ASSERT(746, fileList2_p != NULL);
    if (fileList2_p != NULL) {
        rotAngle(fileList2_p, &pos);
        offsetPlus(fileList2_p, &pos);
    }

    return pos;
}

s16 dMapInfo_n::getMapPlayerAngleY() {
    s32 stayNo = dComIfGp_roomControl_getStayNo();
    s16 angle = 0;

    daPy_py_c* player = daPy_getPlayerActorClass();
    if (player != NULL) {
        angle = player->shape_angle.y;
    }

    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(stayNo);
    if (fileList2_p != NULL) {
        angle += fileList2_p->field_0x1c;
    }

    return angle;
}

const dTres_c::typeGroupData_c* dMapInfo_n::getConstRestartIconPointer() {
    int group_num = dTres_c::getTypeGroupNumber(dTres_c::TYPE_GROUP_RESTART);
    const dTres_c::typeGroupData_c* group_data = dTres_c::getFirstData(dTres_c::TYPE_GROUP_RESTART);

    for (int i = 0; i < group_num && group_data != NULL; i++) {
        if (group_data->getRoomNo() == dComIfGs_getRestartRoomNo()) {
            if (group_data->getSwBit() == 0xFF) {
                break;
            }

            if (group_data->getSwBit() != 0xFF) {
                if (dComIfGs_isSwitch(group_data->getSwBit(), group_data->getRoomNo())) {
                    break;
                }
            }
        }

        group_data = dTres_c::getNextData(group_data);
    }

    return group_data;
}

Vec dMapInfo_n::getMapRestartPos() {
    Vec pos;
    const dTres_c::typeGroupData_c* icon_data = getConstRestartIconPointer();

    if (icon_data != NULL) {
        pos = *icon_data->getPos();
    } else {
        pos = dComIfGs_getRestartRoomPos();
    }

    s32 roomNo = dComIfGs_getRestartRoomNo();
    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(roomNo);
    rotAngle(fileList2_p, &pos);
    offsetPlus(fileList2_p, &pos);
    return pos;
}

s16 dMapInfo_n::getMapRestartAngleY() {
    int angle = dComIfGs_getRestartRoomAngleY();

    const dTres_c::typeGroupData_c* icon_data = getConstRestartIconPointer();
    if (icon_data != NULL) {
        angle = icon_data->getAngleY();
        bool tmp = angle > 0 ? TRUE : FALSE;

        if (tmp) {
            angle = -angle;
        }

        angle = angle * 0x100;
        if (tmp) {
            angle = -angle;
        }
    }

    s32 roomNo = dComIfGs_getRestartRoomNo();
    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(roomNo);
    if (fileList2_p != NULL) {
        angle += fileList2_p->field_0x1c;
    }

    return angle;
}

void dMapInfo_n::getRoomCenter(int i_roomNo, f32* i_roomCenterX, f32* i_roomCenterZ) {
    JUT_ASSERT(893, i_roomCenterX != NULL);
    JUT_ASSERT(894, i_roomCenterZ != NULL);

    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(i_roomNo);
    JUT_ASSERT(896, fileList2_p != NULL);

    if (i_roomCenterX != NULL) {
        *i_roomCenterX = (dStage_FileList2_dt_GetRightRmX(fileList2_p) +
                          dStage_FileList2_dt_GetLeftRmX(fileList2_p)) *
                         0.5f;
    }

    if (i_roomCenterZ != NULL) {
        *i_roomCenterZ = (dStage_FileList2_dt_GetFrontRmZ(fileList2_p) +
                          dStage_FileList2_dt_GetInnerRmZ(fileList2_p)) *
                         0.5f;
    }
}

void dMapInfo_n::getRoomMinMaxXZ(int i_roomNo, f32* i_roomLeftX, f32* i_roomInnerZ,
                                 f32* i_roomRightX, f32* i_roomFrontZ) {
    dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(i_roomNo);
    JUT_ASSERT(940, fileList2_p != NULL);

    if (i_roomLeftX != NULL) {
        *i_roomLeftX = dStage_FileList2_dt_GetLeftRmX(fileList2_p);
    }

    if (i_roomRightX != NULL) {
        *i_roomRightX = dStage_FileList2_dt_GetRightRmX(fileList2_p);
    }

    if (i_roomInnerZ != NULL) {
        *i_roomInnerZ = dStage_FileList2_dt_GetInnerRmZ(fileList2_p);
    }

    if (i_roomFrontZ != NULL) {
        *i_roomFrontZ = dStage_FileList2_dt_GetFrontRmZ(fileList2_p);
    }
}

void dMapInfo_n::getFloorParameter(f32 param_0, s8* i_floorNo, f32* param_2, f32* param_3,
                                   f32* param_4, f32* param_5) {
    f32 gap_level = (f32)dStage_stagInfo_GetGapLevel(dComIfGp_getStageStagInfo());
    f32 range_up = fabsf((f32)dStage_stagInfo_GetRangeUp(dComIfGp_getStageStagInfo()));
    f32 range_down = fabsf((f32)dStage_stagInfo_GetRangeDown(dComIfGp_getStageStagInfo()));
    s8 floorNo = (s8)(f32)std::floor(param_0 / gap_level);

    if (i_floorNo != NULL) {
        *i_floorNo = floorNo;
    }

    f32 fvar1 = floorNo * gap_level;
    if (param_2 != NULL) {
        *param_2 = fvar1;
    }

    if (param_3 != NULL) {
        *param_3 = fvar1 + range_up;
    }

    if (param_4 != NULL) {
        *param_4 = (fvar1 + gap_level) - range_down;
    }

    if (param_5 != NULL) {
        *param_5 = gap_level;
    }
}

s8 dMapInfo_c::mNowStayFloorNo;

int dMapInfo_c::mNowStayRoomNo;

u8 dMapInfo_c::mNowStayFloorNoDecisionFlg;

s8 dMapInfo_c::calcFloorNo(f32 param_0, bool i_chkMinMax, int i_roomNo) {
    f32 sp10;
    f32 spC;
    s8 floorNo;
    dMapInfo_n::getFloorParameter(param_0, &floorNo, NULL, &sp10, &spC, NULL);

    if (param_0 < sp10) {
        if (param_0 >= spC) {
            if (i_roomNo == mNowStayRoomNo && mNowStayFloorNoDecisionFlg &&
                (mNowStayFloorNo == floorNo || mNowStayFloorNo == floorNo + 1))
            {
                floorNo = mNowStayFloorNo;
            } else if (param_0 >= 0.5f * (spC + sp10)) {
                floorNo++;
            }
        }
    } else {
        floorNo++;
    }

    if (i_chkMinMax && i_roomNo >= 0 && i_roomNo < 64) {
        dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(i_roomNo);
        if (fileList2_p != NULL) {
            s8 min_floorNo = dStage_FileList2_dt_GetMinFloorNo(fileList2_p);
            s8 max_floorNo = dStage_FileList2_dt_GetMaxFloorNo(fileList2_p);

            if (floorNo < min_floorNo) {
                floorNo = min_floorNo;
            }

            if (floorNo > max_floorNo) {
                floorNo = max_floorNo;
            }
        }
    }

    return floorNo;
}

s8 dMapInfo_c::calcNowStayFloorNo(f32 param_0, bool i_chkMinMax) {
    f32 sp10;
    f32 spC;
    s8 floorNo;
    dMapInfo_n::getFloorParameter(param_0, &floorNo, NULL, &sp10, &spC, NULL);

    if (mNowStayFloorNoDecisionFlg) {
        if (param_0 < sp10) {
            if (param_0 >= spC && (mNowStayFloorNo == floorNo || mNowStayFloorNo == floorNo + 1)) {
                floorNo = mNowStayFloorNo;
            }
        } else {
            floorNo++;
        }
    } else if (param_0 >= 0.5f * (spC + sp10)) {
        floorNo++;
    }

    if (i_chkMinMax && mNowStayRoomNo >= 0 && mNowStayRoomNo < 64) {
        dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(mNowStayRoomNo);
        if (fileList2_p != NULL) {
            s8 min_floorNo = dStage_FileList2_dt_GetMinFloorNo(fileList2_p);
            s8 max_floorNo = dStage_FileList2_dt_GetMaxFloorNo(fileList2_p);

            if (floorNo < min_floorNo) {
                floorNo = min_floorNo;
            }

            if (floorNo > max_floorNo) {
                floorNo = max_floorNo;
            }
        }
    }

    return floorNo;
}

void dMapInfo_c::move(int i_roomNo, f32 param_1) {
    mNowStayRoomNo = i_roomNo;
    f32 var_f31 = param_1;
    mNowStayFloorNo = calcNowStayFloorNo(var_f31, true);
    mNowStayFloorNoDecisionFlg = true;
}

void dMapInfo_c::init() {
    mNowStayFloorNo = 0;
    mNowStayFloorNoDecisionFlg = false;
    mNowStayRoomNo = -1;
}

void dMapInfo_c::reset() {
    init();
}

void dMapInfo_c::create() {
    init();

    #if DEBUG
    g_mapInfo_HIO.id = mDoHIO_CREATE_CHILD("マップ情報", &g_mapInfo_HIO);
    #endif
}

void dMapInfo_c::remove() {
    #if DEBUG
    mDoHIO_DELETE_CHILD(g_mapInfo_HIO.id);
    #endif
}

dDrawPath_c::layer_data* dMpath_c::mLayerList;

// these are needed for sinit, but its got reversed reg alloc?
f32 dMpath_c::mMinX = FLT_MAX;

f32 dMpath_c::mMaxX = -FLT_MAX;

f32 dMpath_c::mMinZ = FLT_MAX;

f32 dMpath_c::mMaxZ = -FLT_MAX;

f32 dMpath_c::mAllCenterX;

f32 dMpath_c::mAllCenterZ;

f32 dMpath_c::mAllSizeX;

f32 dMpath_c::mAllSizeZ;

static bool data_80450E88;

bool dMpath_c::isExistMapPathData() {
    return data_80450E88;
}

int dMapInfo_c::mNextRoomNo = -1;

s8 dMpath_c::mBottomFloorNo = 127;

s8 dMpath_c::mTopFloorNo = -128;

int dMpath_c::getTopBottomFloorNo(s8* i_topFloorNo, s8* i_bottomFloorNo) {
    if (isExistMapPathData()) {
        if (i_topFloorNo != NULL) {
            *i_topFloorNo = mTopFloorNo;
        }

        if (i_bottomFloorNo != NULL) {
            *i_bottomFloorNo = mBottomFloorNo;
        }
    } else {
        if (i_topFloorNo != NULL) {
            *i_topFloorNo = 0;
        }

        if (i_bottomFloorNo != NULL) {
            *i_bottomFloorNo = 0;
        }
    }

    return 1;
}

void dMpath_c::createWork() {
    mLayerList = new dDrawPath_c::layer_data;
    JUT_ASSERT(1416, mLayerList!=NULL);
}

int dMpath_c::setPointer(dDrawPath_c::room_class* room, s8* param_1, s8* param_2) {
    JUT_ASSERT(1518, room != NULL);

    int var_r6 = 0;
    if ((uintptr_t)room->mpFloor >= 0x80000000) {
        dDrawPath_c::floor_class* floor_p = room->mpFloor;
        for (int i = 0; i < room->mFloorNum; i++) {
            if (floor_p->mFloorNo < *param_1) {
                *param_1 = floor_p->mFloorNo;
            }

            if (floor_p->mFloorNo > *param_2) {
                *param_2 = floor_p->mFloorNo;
            }

            floor_p++;
        }

        dDrawPath_c::floor_class* floor = &room->mpFloor[room->mFloorNum - 1];
        dDrawPath_c::group_class* group = &floor->mpGroup[floor->mGroupNum - 1];

        if (group->mPolyNum != 0) {
            dDrawPath_c::poly_class* poly = &group->mpPoly[group->mPolyNum - 1];
            return (uintptr_t)(poly->mpData + poly->mDataNum) - (uintptr_t)room;
        }

        JUT_ASSERT(1551, group->mLineNum > 0);

        dDrawPath_c::line_class* line = &group->mpLine[group->mLineNum - 1];
        return (uintptr_t)(line->mpData + line->mDataNum) - (uintptr_t)room;
    }
    
    room->mpFloor = (dDrawPath_c::floor_class*)((uintptr_t)room + (uintptr_t)room->mpFloor);
    room->mpFloatData = (f32*)((uintptr_t)room + (uintptr_t)room->mpFloatData);

    dDrawPath_c::floor_class* floor = room->mpFloor;
    int room_uptr = (intptr_t)room;
    for (int i = 0; i < room->mFloorNum; i++) {
        floor->mpGroup = (dDrawPath_c::group_class*)(room_uptr + (uintptr_t)floor->mpGroup);

        dDrawPath_c::group_class* group = floor->mpGroup;
        for (int j = 0; j < floor->mGroupNum; j++) {
            var_r6 = (uintptr_t)group->mpPoly;
            group->mpLine = (dDrawPath_c::line_class*)(room_uptr + (uintptr_t)group->mpLine);

            dDrawPath_c::line_class* line = group->mpLine;
            for (int k = 0; k < group->mLineNum; k++) {
                var_r6 = (uintptr_t)(line->mpData + line->mDataNum);
                line->mpData = (u16*)(room_uptr + (uintptr_t)line->mpData);
                line++;
            }

            group->mpPoly = (dDrawPath_c::poly_class*)(room_uptr + (uintptr_t)group->mpPoly);
            
            dDrawPath_c::poly_class* poly = group->mpPoly;
            for (int l = 0; l < group->mPolyNum; l++) {
                var_r6 = (uintptr_t)(poly->mpData + poly->mDataNum);
                poly->mpData = (u16*)(room_uptr + (uintptr_t)poly->mpData);
                poly++;
            }

            group++;
        }
        
        if (floor->mFloorNo < *param_1) {
            *param_1 = floor->mFloorNo;
        }

        if (floor->mFloorNo > *param_2) {
            *param_2 = floor->mFloorNo;
        }

        floor++;
    }

    return var_r6;
}

#pragma push
#pragma optimization_level 2
void dMpath_c::setPointer(s8 i_roomNo, void* i_data, int i_mapLayerNo) {
    JUT_ASSERT(1660, i_mapLayerNo < 2);
    JUT_ASSERT(1661, (i_roomNo >= 0) && (i_roomNo < 64));

    s32 roomNo;
    dDrawPath_c::room_class* room = (dDrawPath_c::room_class*)((map_path_class*)i_data)->m_entries;

    if (room != NULL) {
        roomNo = i_roomNo;

        dStage_FileList2_dt_c* fileList2_p = dStage_roomControl_c::getFileList2(i_roomNo);
        JUT_ASSERT(1674, fileList2_p != NULL);

        reset();
        data_80450E88 = true;
        int var_r25 = setPointer(room, &mBottomFloorNo, &mTopFloorNo);

        f32 minX = 0.0f;
        f32 maxX = 0.0f;
        f32 minZ = 0.0f;
        f32 maxZ = 0.0f;
        dMapInfo_n::getRoomMinMaxXZ(roomNo, &minX, &minZ, &maxX, &maxZ);

        if (minX < mMinX) {
            mMinX = minX;
        }

        if (maxX > mMaxX) {
            mMaxX = maxX;
        }

        if (minZ < mMinZ) {
            mMinZ = minZ;
        }

        if (maxZ > mMaxZ) {
            mMaxZ = maxZ;
        }

        mAllCenterX = (mMaxX + mMinX) * 0.5f;
        mAllCenterZ = (mMaxZ + mMinZ) * 0.5f;
        mAllSizeX = mMaxX - mMinX;
        mAllSizeZ = mMaxZ - mMinZ;

        mLayerList->mRooms[i_mapLayerNo][(s8)i_roomNo] = room;
    }
}
#pragma pop

void dMpath_c::create() {
    u32 sttype = dStage_stagInfo_GetSTType(dComIfGp_getStage()->getStagInfo());
    if (sttype != ST_BOSS_ROOM) {
        reset();
        data_80450E88 = false;
    }

    dMpath_n::m_texObjAgg.create();
    dMapInfo_c::create();
}

static u8 data_80450636 = 0x01;

void dMpath_c::reset() {
    if (data_80450636) {
        for (int i = 0; i < 0x40; i++) {
            for (int j = 0; j < 2; j++) {
                mLayerList->mRooms[j][i] = NULL;
            }
        }
        mMinX = FLT_MAX;
        mMaxX = -FLT_MAX;
        mMinZ = FLT_MAX;
        mMaxZ = -FLT_MAX;
        mBottomFloorNo = 127;
        mTopFloorNo = -128;
        data_80450636 = 0;
        data_80450E88 = 0;
        dMapInfo_c::reset();
    }
}

void dMpath_c::remove() {
    data_80450636 = 1;
    dMpath_n::m_texObjAgg.remove();
    dMapInfo_c::remove();
}

s8 renderingDAmap_c::calcFloorNoForObjectByMapPathRend(f32 param_0, int i_roomNo) const {
    return dMapInfo_c::calcFloorNo(param_0, true, i_roomNo);
}

void renderingDAmap_c::init(u8* param_0, u16 param_1, u16 param_2, u16 param_3, u16 param_4) {
    mIsDraw = false;
    field_0x4 = param_0;
    mTexWidth = param_1;
    mTexHeight = param_2;
    field_0x20 = param_3;
    field_0x22 = param_4;

    mPosX = 0.0f;
    mPosZ = 0.0f;
    field_0x8 = 1.0f;
    field_0xc = 1.0f;
    mRoomNoSingle = 0;
    mRenderedFloor = 0;
}

void renderingDAmap_c::entry(f32 param_0, f32 param_1, f32 i_cmPerTexel, int i_roomNo,
                             s8 param_4) {
    JUT_ASSERT(1922, (i_roomNo >= 0) && (i_roomNo < 64));

    mPosX = param_0;
    mPosZ = param_1;
    mCmPerTexel = i_cmPerTexel;
    field_0x8 = mCmPerTexel * field_0x20;
    field_0xc = mCmPerTexel * field_0x22;
    mRoomNoSingle = i_roomNo;
    mRenderedFloor = param_4;
    dComIfGd_setCopy2D(this);
}

bool renderingDAmap_c::isSwitch(dDrawPath_c::group_class const* i_group) {
    if (i_group->mSwbit == 0xFF) {
        return true;
    } else if (i_group->field_0x1 == 0) {
        return dComIfGs_isSwitch(i_group->mSwbit, mRoomNo) == false;
    } else {
        return dComIfGs_isSwitch(i_group->mSwbit, mRoomNo) != false;
    }
}

void renderingDAmap_c::draw() {
    renderingMap();
    mIsDraw = true;
}

const GXColor* renderingDAmap_c::getBackColor() const {
    static const GXColor l_mapBaseColor = {4, 0, 0, 0};
    return &l_mapBaseColor;
}

bool renderingDAmap_c::isRenderingFloor(int i_floorNo) {
    return i_floorNo == mRenderedFloor;
}

void renderingDAmap_c::setSingleRoomSetting() {}

bool renderingDAmap_c::isDrawRoom(int param_0, int param_1) const {
    bool rv = hasMap() || param_0 == param_1;
    if (isRendAllRoom()) {
        rv = rv || dMapInfo_n::isVisitedRoom(param_0);
    }
    return rv;
}

void renderingDAmap_c::preDrawPath() {
    Mtx m;
    Vec sp20;
    Vec sp14;
    Vec sp8;

    sp20.x = mPosX;
    sp20.y = mPosZ;
    sp20.z = -5000.0f;

    sp14.x = mPosX;
    sp14.y = mPosZ;
    sp14.z = 5000.0f;

    sp8.x = 0.0f;
    sp8.y = -1.0f;
    sp8.z = 0.0f;

    mDoMtx_lookAt(m, &sp20, &sp14, &sp8, 0);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGB, GX_F32, 0);
    GXSetMisc(GX_MT_XF_FLUSH, 8);
}

void renderingDAmap_c::postDrawPath() {
    GXSetMisc(GX_MT_XF_FLUSH, 0);
}

int renderingDAmap_c::getRoomNoSingle() {
    return mRoomNoSingle;
}

int renderingDAmap_c::getFirstDrawRoomNo() {
    int roomNo = 0;

    if (isRendAllRoom()) {
        if (!isDrawRoom(roomNo, mRoomNoSingle)) {
            roomNo = getNextDrawRoomNo(roomNo);
        }
    } else {
        roomNo = getRoomNoSingle();
    }

    return roomNo;
}

int renderingDAmap_c::getNextDrawRoomNo(int param_0) {
    int i = param_0 + 1;

    if (isRendAllRoom()) {
        if (i >= 64) {
            i = -1;
        } else {
            while (!isDrawRoom(i, mRoomNoSingle)) {
                i++;
                if (i >= 64) {
                    i = -1;
                    break;
                }
            } 
        }
    } else {
        i = -1;
    }

    return i;
}

dDrawPath_c::room_class* renderingDAmap_c::getFirstRoomPointer() {
    dDrawPath_c::room_class* pRoomClass = NULL;
    mRoomNo = getFirstDrawRoomNo();
    if (mRoomNo >= 0) {
        field_0x28 = getFirstDrawLayerNo();

        pRoomClass = dMpath_c::getRoomPointer(field_0x28, mRoomNo);
        if (pRoomClass == NULL) {
            pRoomClass = getNextRoomPointer();
        }
    }

    if(pRoomClass != NULL) {
        setSingleRoomSetting();
    }
    return pRoomClass;
}

dDrawPath_c::room_class* renderingDAmap_c::getNextRoomPointer() {
    dDrawPath_c::room_class* pRoomClass = NULL;
    bool bVar1 = false;
    do  {
        mRoomNo = getNextDrawRoomNo(mRoomNo);
        if (mRoomNo < 0) {
            field_0x28 = getNextDrawLayerNo(field_0x28);
            if (field_0x28 < 0) {
                bVar1 = true;
            } else {
                mRoomNo = getFirstDrawRoomNo();
            }
        }

        if (!bVar1) {
            pRoomClass = dMpath_c::getRoomPointer(field_0x28, mRoomNo);
        }
    } while(pRoomClass == NULL && !bVar1);

    if (pRoomClass != NULL) {
        setSingleRoomSetting();
    } 
    return pRoomClass;
}

bool renderingDAmap_c::isDrawPath() {
    return dMpath_c::isExistMapPathData();
}

int renderingDAmap_c::getFirstDrawLayerNo() {
    return 0;
}

int renderingDAmap_c::getNextDrawLayerNo(int param_0) {
    int layerNo = param_0 + 1;
    if (layerNo >= 2) {
        layerNo = -1;
    }

    return layerNo;
}

void renderingPlusDoorAndCursor_c::afterDrawPath() {
    renderingPlusDoor_c::afterDrawPath();
    bool check_floor = isCheckFloor();

    if (isRendCursor() && isRendRestart()) {
        bool tmp = true;

        if (check_floor) {
            s8 calc_floor = dMapInfo_c::calcFloorNo(dMapInfo_n::getMapRestartPos().y, true,
                                                    dComIfGs_getRestartRoomNo());
            if (calc_floor != mRenderedFloor) {
                tmp = false;
            }
        }

        if (tmp) {
            int tmp2 = 0x1F;
            if (mRoomNoSingle != dComIfGs_getRestartRoomNo()) {
                tmp2 = 0x20;
            }

            f32 cursor_size = getRestartCursorSize();
            s16 angle_y = dMapInfo_n::getMapRestartAngleY();
            drawCursor(dMapInfo_n::getMapRestartPos(), angle_y, tmp2, cursor_size);
        }
    }

    if (mRoomNoSingle >= 0 && isRendIcon()) {
        drawTreasure();
    }

    if (isRendCursor() && daPy_getPlayerActorClass() != NULL) {
        f32 cursor_size = getPlayerCursorSize();
        drawCursor(dMapInfo_n::getMapPlayerPos(), dMapInfo_n::getMapPlayerAngleY(), 0x1E,
                   cursor_size);
    }

    if (mRoomNoSingle >= 0 && isRendIcon()) {
        drawTreasureAfterPlayer();
    }
}

void renderingPlusDoor_c::afterDrawPath() {
    if (mRoomNoSingle >= 0 && isRendDoor()) {
        drawDoor1();
        drawDoor2();
    }
}

void renderingPlusDoor_c::drawDoor1() {
    dStage_KeepDoorInfo* door = dStage_GetKeepDoorInfo();
    stage_tgsc_data_class* data = door->mDrTgData;

    drawDoorCommon(data, door->mNum, true);
}

void renderingPlusDoor_c::drawDoor2() {
    dStage_KeepDoorInfo* door = dStage_GetRoomKeepDoorInfo();
    stage_tgsc_data_class* data = door->mDrTgData;

    drawDoorCommon(data, door->mNum, false);
}

static const GXColor l_doorWhite = {100, 0, 0, 0};

static const GXColor l_doorWhiteNoStay = {108, 0, 0, 0};

static const GXColor l_doorWhite2 = {100, 0, 0, 0};

static const GXColor l_doorWhiteNoStay2 = {108, 0, 0, 0};

void renderingPlusDoor_c::drawDoorCommon(stage_tgsc_data_class const* i_doorData, int i_dataNum,
                                         bool param_2) {
    static const u8 l_tex0[8] = {0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00, 0x01};
    int prm0;
    int prm1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGBA, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_RGB565, 0);
    GXSetArray(GX_VA_TEX0, (void*)l_tex0, 2);

    setTevSettingIntensityTextureToCI();

    for (int i = 0; i < i_dataNum; i++, i_doorData++) {
        prm0 = (i_doorData->base.parameters >> 0xD) & 0x3F;
        prm1 = (i_doorData->base.parameters >> 0x13) & 0x3F;

        if (checkDispDoorS(prm0, prm1, i_doorData->base.position.y)) {
            GXLoadTexObj(dMpath_n::m_texObjAgg.getTexObjPointer(0), GX_TEXMAP0);
            drawNormalDoorS(i_doorData, prm0, prm1, param_2);
        }
    }

    setTevSettingNonTextureDirectColor();
}

bool renderingPlusDoor_c::checkDispDoorS(int param_0, int param_1, f32 param_2) {
    if (isRendAllRoom()) {
        if (!hasMap() && (!dMapInfo_n::isVisitedRoom(param_0) && param_0 != mRoomNoSingle) &&
            (!dMapInfo_n::isVisitedRoom(param_1) && param_1 != mRoomNoSingle))
        {
            return false;
        }
    } else if (param_0 != mRoomNoSingle && param_1 != mRoomNoSingle) {
        return false;
    }

    if (mRenderedFloor == calcFloorNoForObjectByMapPathRend(param_2, param_0) ||
        mRenderedFloor == calcFloorNoForObjectByMapPathRend(param_2, param_1))
    {
        return true;
    }

    return false;
}

static Vec const l_100x100BoxVertexList[4] = {
    {-50.0f, -50.0f, 0.0f},
    {50.0f, -50.0f, 0.0f},
    {50.0f, 50.0f, 0.0f},
    {-50.0f, 50.0f, 0.0f},
};

void renderingPlusDoor_c::drawNormalDoorS(stage_tgsc_data_class const* i_doorData, int i_roomNo,
                                          int param_2, bool param_3) {
    if (i_roomNo == dComIfGp_roomControl_getStayNo() || param_2 == dComIfGp_roomControl_getStayNo())
    {
        GXSetTevColor(GX_TEVREG1, l_doorWhite);
        GXSetTevColor(GX_TEVREG2, l_doorWhite2);
    } else {
        GXSetTevColor(GX_TEVREG1, l_doorWhiteNoStay);
        GXSetTevColor(GX_TEVREG2, l_doorWhiteNoStay2);
    }

    Vec spC;
    spC.x = i_doorData->base.position.x;
    spC.y = i_doorData->base.position.y;
    spC.z = i_doorData->base.position.z;

    if (param_3) {
        dMapInfo_n::correctionOriginPos(i_roomNo, &spC);
    }

    mDoMtx_stack_c::transS(spC.x, spC.z, 0.0f);
    mDoMtx_stack_c::ZrotM(i_doorData->base.angle.y);
    mDoMtx_stack_c::scaleM(6.0f, 6.0f, 1.0f);

    Vec sp18[4];
    mDoMtx_stack_c::multVecArray(l_100x100BoxVertexList, sp18, 4);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (u8 i = 0; i < 4; i++) {
        GXPosition3f32(sp18[i].x, sp18[i].y, sp18[i].z);
        GXTexCoord1x8(i);
    }
    GXEnd();
}

bool renderingDAmap_c::isDrawRoomIcon(int param_0, int param_1) const {
    return isDrawRoom(param_0, param_1);
}

bool renderingDAmap_c::isDrawIconSingle(dTres_c::data_s const* data, int param_1, int param_2,
                                        bool param_3, bool param_4, Vec const* param_5) const {
    UNUSED(param_3);

    JUT_ASSERT(2663, data != NULL);

    bool var_r30 = false;
    bool draw_room_icon = isDrawRoomIcon(data->mRoomNo, param_1);
    bool tmp = false;

    int floorNo;
    if (param_4) {
        floorNo = calcFloorNoForObjectByMapPathRend(param_5->y, data->mRoomNo);
        if (floorNo == param_2) {
            tmp = true;
        }
    }

    return isDrawIconSingle2(data, tmp, draw_room_icon, param_1);
}

dTres_c::typeGroupData_c* renderingPlusDoorAndCursor_c::getFirstData(u8 param_0) {
    return dTres_c::getFirstData((int)param_0);
}

dTres_c::typeGroupData_c*
renderingPlusDoorAndCursor_c::getNextData(dTres_c::typeGroupData_c* param_0) {
    return dTres_c::getNextData(param_0);
}

const Vec*
renderingPlusDoorAndCursor_c::getIconPosition(dTres_c::typeGroupData_c* i_typeGroupData) const {
    return i_typeGroupData->getPos();
}

int renderingDAmap_c::getIconGroupNumber(u8 param_0) const {
    return dTres_c::getTypeGroupNumber(param_0);
}

static const GXColor l_entranceStartColor = {148, 0, 0, 0};

static const GXColor l_entranceLv8StartColor = {156, 0, 0, 0};

static const GXColor l_treasureStartColor = {124, 0, 0, 0};

static const GXColor l_smallKeyStartColor = {132, 0, 0, 0};

static const GXColor l_bossStartColor = {136, 0, 0, 0};

static const GXColor l_npc0StartColor = {140, 0, 0, 0};

static const GXColor l_destinationStartColor = {144, 0, 0, 0};

static const GXColor l_npcYkmStartColor = {140, 0, 0, 0};

static const GXColor l_npcYkwStartColor = {140, 0, 0, 0};

static const GXColor l_tksStartColor = {164, 0, 0, 0};

struct treasureDispData {
    /* 0x0 */ u8 field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ const GXColor* field_0x8;
};

void renderingPlusDoorAndCursor_c::drawTreasure() {
    static const u8 l_iconTex0[8] = {0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00};
    static const GXColor tboxNotStayColor = {128, 0, 0, 0};
    static const treasureDispData l_treasureDispList[4] = {
        {1, 2, &l_entranceStartColor},
        {8, 5, &l_entranceLv8StartColor},
        {0, 1, &l_treasureStartColor},
        {5, 3, &l_destinationStartColor},
    };

    const bool rend_all_room = isRendAllRoom();

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGB, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_RGB565, 0);
    GXSetArray(GX_VA_TEX0, (void*)l_iconTex0, 2);

    setTevSettingIntensityTextureToCI();

    for (int i = 0; i < 4; i++) {
        dTres_c::typeGroupData_c* typeGroupData_p;
        u8 tmp = l_treasureDispList[i].field_0x0;
        typeGroupData_p = getFirstData(tmp);
        int group_num = getIconGroupNumber(tmp);

        if (group_num != 0) {
            JUT_ASSERT(0xaf9, typeGroupData_p != NULL);

            f32 icon_size = getIconSize(tmp) * mCmPerTexel;
            f32 icon_size_2 = icon_size;

            GXInvalidateTexAll();
            GXLoadTexObj(dMpath_n::m_texObjAgg.getTexObjPointer(l_treasureDispList[i].field_0x4), GX_TEXMAP0);
            GXColor sp18;
            sp18 = *l_treasureDispList[i].field_0x8;

            GXSetTevColor(GX_TEVREG1, sp18);

            sp18.r += (u8)4;
            GXSetTevColor(GX_TEVREG2, sp18);

            for (int j = 0; j < group_num && typeGroupData_p != NULL; j++) {
                const Vec* icon_pos = getIconPosition(typeGroupData_p);

                if (tmp == 0) {
                    if (mRoomNoSingle != typeGroupData_p->getRoomNo()) {
                        sp18 = tboxNotStayColor;
                    } else {
                        sp18 = l_treasureStartColor;
                    }

                    GXSetTevColor(GX_TEVREG1, sp18);

                    sp18.r += (u8)4;
                    GXSetTevColor(GX_TEVREG2, sp18);
                }

                if (isDrawAreaCheck(*icon_pos) &&
                    isDrawIconSingle(typeGroupData_p->getConstDataPointer(), mRoomNoSingle,
                                     mRenderedFloor, rend_all_room, true, icon_pos))
                {
                    drawIconSingle(*icon_pos, icon_size, icon_size_2);
                }

                typeGroupData_p = getNextData(typeGroupData_p);
            }
        }
    }

    setTevSettingNonTextureDirectColor();
}

void renderingPlusDoorAndCursor_c::drawTreasureAfterPlayer() {
    static const treasureDispData l_treasureDispList[11] = {
        {16, 4, &l_tksStartColor},     {2, 4, &l_smallKeyStartColor}, {10, 4, &l_npc0StartColor},
        {9, 4, &l_npc0StartColor},     {14, 4, &l_npcYkwStartColor},  {13, 4, &l_npcYkmStartColor},
        {15, 4, &l_npc0StartColor},    {11, 4, &l_npc0StartColor},    {12, 4, &l_npc0StartColor},
        {4, 4, &l_smallKeyStartColor}, {3, 4, &l_bossStartColor},
    };
    static const u8 l_iconTex0[8] = {0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00};
    static const GXColor tboxNotStayColor = {0x80, 0x00, 0x00, 0x00};

    const bool rend_all_room = isRendAllRoom();

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGB, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_CLR_RGBA, GX_RGB565, 0);
    GXSetArray(GX_VA_TEX0, (void*)l_iconTex0, 2);

    setTevSettingIntensityTextureToCI();

    for (int i = 0; i < 11; i++) {
        dTres_c::typeGroupData_c* typeGroupData_p;
        u8 tmp = l_treasureDispList[i].field_0x0;
        typeGroupData_p = getFirstData(tmp);
        int group_num = getIconGroupNumber(tmp);

        if (group_num != 0) {
            JUT_ASSERT(0xb7e, typeGroupData_p != NULL);

            f32 icon_size = getIconSize(tmp) * mCmPerTexel;
            f32 icon_size_2 = icon_size;

            GXInvalidateTexAll();
            GXLoadTexObj(dMpath_n::m_texObjAgg.getTexObjPointer(l_treasureDispList[i].field_0x4), GX_TEXMAP0);
            GXColor sp18;
            sp18 = *l_treasureDispList[i].field_0x8;

            GXSetTevColor(GX_TEVREG1, sp18);

            sp18.r += (u8)4;
            GXSetTevColor(GX_TEVREG2, sp18);

            for (int j = 0; j < group_num && typeGroupData_p != NULL; j++) {
                const Vec* icon_pos = getIconPosition(typeGroupData_p);

                if (tmp == 0) {
                    if (mRoomNoSingle != typeGroupData_p->getRoomNo()) {
                        sp18 = tboxNotStayColor;
                    } else {
                        sp18 = l_treasureStartColor;
                    }

                    GXSetTevColor(GX_TEVREG1, sp18);

                    sp18.r += (u8)4;
                    GXSetTevColor(GX_TEVREG2, sp18);
                }

                if (isDrawAreaCheck(*icon_pos) &&
                    isDrawIconSingle(typeGroupData_p->getConstDataPointer(), mRoomNoSingle,
                                     mRenderedFloor, rend_all_room, true, icon_pos))
                {
                    drawIconSingle(*icon_pos, icon_size, icon_size_2);
                }

                typeGroupData_p = getNextData(typeGroupData_p);
            }
        }
    }

    setTevSettingNonTextureDirectColor();
}

void renderingPlusDoorAndCursor_c::drawIconSingle(Vec const& param_0, f32 param_1, f32 param_2) {
    static f32 const l_iconPosData[4][2] = {
        {-50.0f, 50.0f},
        {50.0f, 50.0f},
        {50.0f, -50.0f},
        {-50.0f, -50.0f},
    };

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (u8 i = 0; i < 4; i++) {
        GXPosition2f32(param_0.x + param_1 * l_iconPosData[i][0],
                       param_0.z + param_2 * l_iconPosData[i][1]);
        GXTexCoord1x8(i);
    }

    GXEnd();
}

void renderingPlusDoorAndCursor_c::drawCursor(Vec const& param_0, s16 param_1, int param_2,
                                              f32 param_3) {
    static Vec const l_offset[3] = {
        {0.0f, 0.0f, 400.0f},
        {-200.0f, 0.0f, -240.0f},
        {200.0f, 0.0f, -240.0f},
    };

    static GXColor l_cursorColor = {120, 0, 0, 0};

    f32 temp_f3 = param_3 / 640.0f;
    f32 temp_f31 = temp_f3 * (field_0x8 / field_0x20);
    f32 temp_f30 = temp_f3 * (field_0xc / field_0x22);

    mDoMtx_stack_c::transS(param_0.x, 0.0f, param_0.z);
    mDoMtx_stack_c::scaleM(temp_f31, 1.0f, temp_f30);
    mDoMtx_stack_c::YrotM(param_1);

    Vec offset[3];
    for (int i = 0; i < 3; i++) {
        mDoMtx_stack_c::multVec(&l_offset[i], &offset[i]);
    }

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_CLR_RGB, GX_F32, 0);

    l_cursorColor.r = param_2 * 4;
    GXSetTevColor(GX_TEVREG0, l_cursorColor);

    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
    for (int i = 0; i < 3; i++) {
        GXPosition2f32(offset[i].x, offset[i].z);
    }

    GXEnd();
}

void renderingPlusDoor_c::beforeDrawPath() {}
