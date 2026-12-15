#ifndef D_D_TRESURE_H
#define D_D_TRESURE_H

#include <mtx.h>

class dTres_c {
public:
    enum typeGroup_e {
        TYPE_GROUP_TBOX,
        TYPE_GROUP_ENTRANCE,
        TYPE_GROUP_SMALL_KEY,
        TYPE_GROUP_BOSS,
        TYPE_GROUP_LIGHT_DROP,
        TYPE_GROUP_DESTINATION,
        TYPE_GROUP_GOLD_WOLF,
        TYPE_GROUP_RESTART,
        TYPE_GROUP_ENTRANCE_LV8,
        TYPE_GROUP_NPC0,
        TYPE_GROUP_COACH,
        TYPE_GROUP_CARRY_IRON,
        TYPE_GROUP_CARRY_LIGHT,
        TYPE_GROUP_SNOW_MAN,
        TYPE_GROUP_SNOW_WOMAN,
        TYPE_GROUP_C_STATUE,
        TYPE_GROUP_TKS,

        TYPE_GROUP_ENUM_NUMBER,
    };

    struct data_s {
        /* 0x00 */ u8 mNo;
        /* 0x01 */ s8 mRoomNo;
        /* 0x02 */ u8 mStatus;
        /* 0x03 */ u8 mArg1;
        /* 0x04 */ Vec mPos;
        /* 0x10 */ u8 mSwBit;
        /* 0x11 */ u8 mType;
        /* 0x12 */ u8 mArg2;
        /* 0x13 */ s8 mAngleY;
    };

    class typeGroupData_c : public data_s {
    public:
        data_s* getDataPointer() { return (data_s*)this; }
        const data_s* getConstDataPointer() const { return (data_s*)this; }
        u8 getNo() const { return mNo; }
        void setNo(u8 no) { mNo = no; }
        s8 getRoomNo() const { return mRoomNo; }
        void setRoomNo(s8 roomNo) { mRoomNo = roomNo; }
        u8 getStatus() const { return mStatus; }
        void setStatus(u8 status) { mStatus = status; }
        void setArg1(u8 arg1) { mArg1 = arg1; }
        const Vec* getPos() const { return &mPos; }
        void setPos(const Vec& pos) { mPos = pos; }
        u8 getSwBit() const { return mSwBit; }
        void setSwBit(u8 swBit) { mSwBit = swBit; }
        void setType(u8 type) { mType = type; }
        void setArg2(u8 arg2) { mArg2 = arg2; }
        s8 getAngleY() const { return mAngleY; }
        void setAngleY(s8 angleY) { mAngleY = angleY; }
        typeGroupData_c* getNextDataPointer() const { return mNextData; }
        void setNextDataPointer(typeGroupData_c* data) { mNextData = data; }
        u8 getTypeGroupNo() { return mTypeGroupNo; }
        void setTypeGroupNo(u8 no) { mTypeGroupNo = no; }
        u8 getArg1() const { return mArg1; }
        u8 getArg2() const { return mArg2; }

        /* 0x14 */ typeGroupData_c* mNextData;
        /* 0x18 */ u8 mTypeGroupNo;
    };  // Size: 0x1C

    struct list_class {
        /* 0x0 */ int field_0x0;
        /* 0x4 */ typeGroupData_c* mData;
        /* 0x8 */ u8 mNumber;
    };

    struct type_group_list {
        /* 0x0 */ typeGroupData_c* mpFirstData;
        /* 0x4 */ typeGroupData_c* field_0x4;
        /* 0x8 */ u8 mNumber;  // switch ID
    };

    static int createWork();
    static void create();
    static void remove();
    static void reset();
    static void addData(dTres_c::list_class* i_list, s8 i_roomNo);
    static void checkTreasureBox(dTres_c::data_s* i_data);
    static void onStatus(u8 i_typeGroupNo, int i_no, int i_flag);
    static void offStatus(u8 i_typeGroupNo, int i_no, int i_flag);
    static BOOL chkStatus(const dTres_c::data_s* i_data, int i_flag);
    static bool getBossIconFloorNo(int* o_floorNo);
    static typeGroupData_c* getFirstData(u8 i_typeGroupNo);
    static typeGroupData_c* getNextData(dTres_c::typeGroupData_c* i_typeGroupData);
    static typeGroupData_c* getNextData(dTres_c::typeGroupData_c const* i_typeGroupData);
    static void setPosition(int i_no, u8 i_typeGroupNo, Vec const* i_pos, int i_roomNo);
    static u8 getTypeGroupNoToType(u8 i_typeGroupNo);
    static u8 getTypeToTypeGroupNo(u8 i_typeGroupNo);

    static u8 getTypeGroupNumber(int i_typeGroupNo) {
        return mTypeGroupListAll[i_typeGroupNo].mNumber;
    }

    static void setPosition(int i_no, const Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_TBOX, i_pos, -1);
    }

    static void setLightDropPostion(int i_no, const Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_LIGHT_DROP, i_pos, -1);
    }

    static void setIconPositionOfCarryLight(int i_no, const Vec* i_pos, int i_roomNo) {
        setPosition(i_no, TYPE_GROUP_CARRY_LIGHT, i_pos, i_roomNo);
    }

    static void setIconPositionOfCstatue(int i_no, const Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_C_STATUE, i_pos, -1);
    }

    static void setCarryIron(int i_no, const Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_CARRY_IRON, i_pos, -1);
    }

    static void setNpcYkmPosition(int i_no, Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_SNOW_MAN, i_pos, -1);
    }

    static void setNpcYkwPosition(int i_no, Vec* i_pos) {
        setPosition(i_no, TYPE_GROUP_SNOW_WOMAN, i_pos, -1);
    }

    static void setCoachPosition(int i_no, const Vec* i_pos, int i_roomNo) {
        setPosition(i_no, TYPE_GROUP_COACH, i_pos, i_roomNo);
    }

    static void offStatus(int i_no, int i_flag) {
        offStatus(TYPE_GROUP_TBOX, i_no, i_flag);
    }

    static typeGroupData_c* getTypeGroupData() {
        return mTypeGroupData;
    }

    static const char* getTresTypeGroupString(int i_typeGroupNo) {
        return mTresTypeGroupString[i_typeGroupNo];
    }

    static u8 const typeToTypeGroup[TYPE_GROUP_ENUM_NUMBER][2];
    static type_group_list mTypeGroupListAll[TYPE_GROUP_ENUM_NUMBER];
    static typeGroupData_c* mTypeGroupData;
    static u16 mNum;
    static const char* mTresTypeGroupString[TYPE_GROUP_ENUM_NUMBER];
};

#endif /* D_D_TRESURE_H */
