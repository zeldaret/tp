#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_tresure.h"
#include "d/d_com_inf_game.h"
#include "d/d_map_path_dmap.h"
#include "d/d_path.h"
#include "SSystem/SComponent/c_math.h"

static bool data_80450680 = true;

const char* dTres_c::mTresTypeGroupString[dTres_c::TYPE_GROUP_ENUM_NUMBER] = {
    "TBOX",
    "ENTRANCE",
    "SMALL_KEY",
    "BOSS",
    "LIGHT_DROP",
    "DESTINATION",
    "GOLD WOLF",
    "RESTART",
    "ENTRANCE_LV8",
    "NPC0",
    "COACH",
    "CARRY_IRON",
    "CARRY_LIGHT",
    "SNOW_MAN",
    "SNOW_WOMAN",
    "C_STATUE",
    "TKS",
};

dTres_c::typeGroupData_c* dTres_c::mTypeGroupData;

int dTres_c::createWork() {
    mTypeGroupData = new dTres_c::typeGroupData_c[64];
    JUT_ASSERT(56, mTypeGroupData != NULL);
    return 1;
}

void dTres_c::create() {
    u32 sttype = dStage_stagInfo_GetSTType(dComIfGp_getStage()->getStagInfo());
    if (sttype != ST_BOSS_ROOM) {
        reset();
    }
}

void dTres_c::remove() {
    data_80450680 = true;
}

dTres_c::type_group_list dTres_c::mTypeGroupListAll[dTres_c::TYPE_GROUP_ENUM_NUMBER];

u16 dTres_c::mNum;

void dTres_c::reset() {
    if (data_80450680) {
        mNum = 0;
        data_80450680 = false;

        for (int i = 0; i < TYPE_GROUP_ENUM_NUMBER; i++) {
            mTypeGroupListAll[i].mpFirstData = NULL;
            mTypeGroupListAll[i].field_0x4 = NULL;
            mTypeGroupListAll[i].mNumber = 0;
        }
    }
}

void dTres_c::addData(dTres_c::list_class* i_list, s8 i_roomNo) {
    u32 sttype = dStage_stagInfo_GetSTType(dComIfGp_getStage()->getStagInfo());
    if (sttype == ST_BOSS_ROOM) {
        return;
    }

    reset();

    data_s* listData = i_list->mData;
    typeGroupData_c* groupData = &mTypeGroupData[mNum];
    int typeGroupNo;
    for (int i = 0; i < i_list->field_0x0; i++) {
        JUT_ASSERT(175, mNum < dSv_memBit_c::TBOX_MAX);
        data_s* sp10 = (data_s*)groupData->getDataPointer();

        *sp10 = *listData;
        sp10->mRoomNo = i_roomNo;
        sp10->mStatus = 0;

        typeGroupNo = getTypeToTypeGroupNo(sp10->mType);
        JUT_ASSERT(186, (typeGroupNo >= 0) && (typeGroupNo < TYPE_GROUP_ENUM_NUMBER));

        groupData->setNextDataPointer(NULL);
        groupData->setTypeGroupNo(typeGroupNo);

        type_group_list* typeGroupList = mTypeGroupListAll + typeGroupNo;
        if (typeGroupList->mpFirstData == NULL) {
            typeGroupList->mpFirstData = groupData;
        }
        if (typeGroupList->field_0x4 != NULL) {
            typeGroupList->field_0x4->setNextDataPointer(groupData);
        }
        typeGroupList->field_0x4 = groupData;
        typeGroupList->mNumber++;

        JUT_ASSERT(205, typeGroupList != NULL);
        JUT_ASSERT(206, typeGroupList->mNumber < dSv_memBit_c::TBOX_MAX);

        switch (sp10->mType) {
        case 0xFF:
            checkTreasureBox(sp10);
            break;
        }

        listData++;
        groupData++;
        mNum++;
        JUT_ASSERT(218, mNum <= dSv_memBit_c::TBOX_MAX);
    }
}

void dTres_c::checkTreasureBox(dTres_c::data_s* i_data) {
    if (i_data->mSwBit != 0xff && i_data->mArg1 != 0xff) {
        bool sp8 = false;
        dPath* path = dPath_GetRoomPath(i_data->mArg1, -1);
        dPnt* point;

        if (path == NULL) return;

        if (i_data->mArg2 == 0) {
            s16 sVar5 = 0;
            for (int i = 0; i < 4; i++) {
                int sStack_62;
                if (dComIfGs_isSwitch(i_data->mSwBit + i, i_data->mRoomNo)) {
                    sStack_62 = (1 << i);
                } else {
                    sStack_62 = 0;
                }
                sVar5 += sStack_62;
            }

            if (sVar5 != 0) {
                s16 rotY = cM_deg2s((sVar5 - 1) * 24 + 12);

                cXyz start_pos;
                cXyz end_pos;
                start_pos = path->m_points[0].m_position;
                end_pos = path->m_points[path->m_num - 1].m_position;

                f32 xz_dist = start_pos.absXZ(end_pos);
                cXyz pos(0.0f, 0.0f, xz_dist);
                mDoMtx_stack_c::YrotS(rotY);
                mDoMtx_stack_c::multVec(&pos, &pos);
                pos += start_pos;
                pos.y = end_pos.y;

                i_data->mPos.x = pos.x;
                i_data->mPos.y = pos.y;
                i_data->mPos.z = pos.z;
            } else {
                point = &path->m_points[0];
                i_data->mPos.x = point->m_position.x;
                i_data->mPos.y = point->m_position.y;
                i_data->mPos.z = point->m_position.z;
            }

            dMapInfo_n::correctionOriginPos(i_data->mRoomNo, &i_data->mPos);
        } else {
            if (dComIfGs_isSwitch(i_data->mSwBit, i_data->mRoomNo)) {
                point = &path->m_points[path->m_num - 1];
            } else {
                point = &path->m_points[0];
            }

            i_data->mPos.x = point->m_position.x;
            i_data->mPos.y = point->m_position.y;
            i_data->mPos.z = point->m_position.z;
            dMapInfo_n::correctionOriginPos(i_data->mRoomNo, &i_data->mPos);
        }
    }
}

void dTres_c::onStatus(u8 i_typeGroupNo, int i_no, int i_flag) {
    typeGroupData_c* groupData = getFirstData(i_typeGroupNo);
    int number = getTypeGroupNumber(i_typeGroupNo);

    int i;
    u8 status;
    for (i = 0; i < number; i++) {
        if (i_no == groupData->getNo()) {
            status = groupData->getStatus();

            cLib_onBit<u8>(status, i_flag);
            groupData->setStatus(status);
        }
        groupData = getNextData(groupData);
    }
}

void dTres_c::offStatus(u8 i_typeGroupNo, int i_no, int i_flag) {
    typeGroupData_c* groupData = getFirstData(i_typeGroupNo);
    int number = getTypeGroupNumber(i_typeGroupNo);

    int i;
    u8 status;
    for (i = 0; i < number; i++) {
        if (i_no == groupData->getNo()) {
            status = groupData->getStatus();

            cLib_offBit<u8>(status, i_flag);
            groupData->setStatus(status);
        }
        groupData = getNextData(groupData);
    }
}

BOOL dTres_c::chkStatus(const dTres_c::data_s* i_data, int i_flag) {
    int status = i_data->mStatus;
    return cLib_checkBit<u8>(status, i_flag);
}

bool dTres_c::getBossIconFloorNo(int* o_floorNo) {
    bool ret;

    if (o_floorNo == NULL) {
        return 0;
    }

    ret = false;
    *o_floorNo = 0;

    typeGroupData_c* groupData = getFirstData(TYPE_GROUP_BOSS);
    if (groupData != NULL && dComIfGs_isDungeonItemCompass()) {
        if ((groupData->getSwBit() == 0xFF
             || (groupData->getSwBit() != 0xFF
                 && dComIfGs_isSwitch(groupData->getSwBit(), groupData->getRoomNo())
                )
            ) && !dComIfGs_isStageBossEnemy())
        {
            *o_floorNo = dMapInfo_c::calcFloorNo(groupData->getPos()->y, true, groupData->getRoomNo());
            ret = true;
        }
    }

    return ret;
}

dTres_c::typeGroupData_c* dTres_c::getFirstData(u8 i_typeGroupNo) {
    type_group_list* list = &mTypeGroupListAll[i_typeGroupNo];
    if (list == NULL) {
        return NULL;
    }

    int number = list->mNumber;
    if (number == 0) {
        return NULL;
    }

    return list->mpFirstData;
}

dTres_c::typeGroupData_c* dTres_c::getNextData(dTres_c::typeGroupData_c* i_typeGroupData) {
    if (i_typeGroupData == NULL) {
        return NULL;
    }

    return i_typeGroupData->getNextDataPointer();
}

dTres_c::typeGroupData_c* dTres_c::getNextData(dTres_c::typeGroupData_c const* i_typeGroupData) {
    if (i_typeGroupData == NULL) {
        return NULL;
    }

    return i_typeGroupData->getNextDataPointer();
}

void dTres_c::setPosition(int i_no, u8 i_typeGroupNo, Vec const* i_pos, int i_roomNo) {
    JUT_ASSERT(569, i_pos != NULL);

    typeGroupData_c* groupData = getFirstData(i_typeGroupNo);

    int number = getTypeGroupNumber(i_typeGroupNo);
    int i;
    Vec pos;
    for (i = 0; i < number; i++) {
        if (i_no == groupData->getNo()) {
            pos = *i_pos;

            if (i_roomNo >= 0) {
                groupData->setRoomNo(i_roomNo);
            }

            dMapInfo_n::correctionOriginPos(groupData->getRoomNo(), &pos);
            groupData->setPos(pos);
            return;
        }
    
        groupData = groupData->getNextDataPointer();
    }
}

u8 const dTres_c::typeToTypeGroup[dTres_c::TYPE_GROUP_ENUM_NUMBER][2] = {
    /* TBOX         */ {0xFF, TYPE_GROUP_TBOX},
    /* ENTRANCE     */ {0x00, TYPE_GROUP_ENTRANCE},
    /* SMALL_KEY    */ {0x01, TYPE_GROUP_SMALL_KEY},
    /* BOSS         */ {0x02, TYPE_GROUP_BOSS},
    /* LIGHT_DROP   */ {0x03, TYPE_GROUP_LIGHT_DROP},
    /* DESTINATION  */ {0x04, TYPE_GROUP_DESTINATION},
    /* GOLD_WOLF    */ {0x05, TYPE_GROUP_GOLD_WOLF},
    /* RESTART      */ {0x06, TYPE_GROUP_RESTART},
    /* ENTRANCE_LV8 */ {0x07, TYPE_GROUP_ENTRANCE_LV8},
    /* NPC0         */ {0x80, TYPE_GROUP_NPC0},
    /* COACH        */ {0x81, TYPE_GROUP_COACH},
    /* CARRY_IRON   */ {0x82, TYPE_GROUP_CARRY_IRON},
    /* CARRY_LIGHT  */ {0x83, TYPE_GROUP_CARRY_LIGHT},
    /* SNOW_MAN     */ {0x84, TYPE_GROUP_SNOW_MAN},
    /* SNOW_WOMAN   */ {0x85, TYPE_GROUP_SNOW_WOMAN},
    /* C_STATUE     */ {0x87, TYPE_GROUP_C_STATUE},
    /* TKS          */ {0x88, TYPE_GROUP_TKS},
};

u8 dTres_c::getTypeGroupNoToType(u8 i_typeGroupNo) {
    JUT_ASSERT(651, i_typeGroupNo < TYPE_GROUP_ENUM_NUMBER);
    return typeToTypeGroup[i_typeGroupNo][0];
}

u8 dTres_c::getTypeToTypeGroupNo(u8 i_type) {
    int rt = TYPE_GROUP_ENUM_NUMBER;
    for (int i = 0; i < TYPE_GROUP_ENUM_NUMBER; i++) {
        if (i_type == typeToTypeGroup[i][0]) {
            rt = typeToTypeGroup[i][1];
            break;
        }
    }

    JUT_ASSERT(674, rt < TYPE_GROUP_ENUM_NUMBER);
    return rt;
}
