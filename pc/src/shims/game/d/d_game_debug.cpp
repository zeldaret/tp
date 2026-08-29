/**
 * d_game_debug_pc.cpp
 *
 * PC stub implementations for game debug features and HIO classes.
 */

#include <dolphin/types.h>

// dComIfG_isSceneResetButton stub
bool dComIfG_isSceneResetButton() { return false; }

// dStage_roomControl_c::mBgp stub
class dStage_roomControl_c {
public:
    static void** mBgp;
};

void** dStage_roomControl_c::mBgp = nullptr;

// dMeter HIO pointer stubs
class dMfm_HIO_c {
public:
    static void* mMySelfPointer;
    static void* l_list;
};

void* dMfm_HIO_c::mMySelfPointer = nullptr;
void* dMfm_HIO_c::l_list = nullptr;

class dMdm_HIO_c {
public:
    static void* mMySelfPointer;
};

void* dMdm_HIO_c::mMySelfPointer = nullptr;

// dScnPly_preset_HIO_c stub
class JORReflexible;
class dScnPly_preset_HIO_c {
public:
    dScnPly_preset_HIO_c();
    virtual ~dScnPly_preset_HIO_c();
    void exePreset();
};

dScnPly_preset_HIO_c::dScnPly_preset_HIO_c() {}
dScnPly_preset_HIO_c::~dScnPly_preset_HIO_c() {}
void dScnPly_preset_HIO_c::exePreset() {}

// dSvBit_HIO_c stub - needs vtable
class dSvBit_HIO_c {
public:
    dSvBit_HIO_c();
    virtual ~dSvBit_HIO_c();
};

dSvBit_HIO_c::dSvBit_HIO_c() {}
dSvBit_HIO_c::~dSvBit_HIO_c() {}

// dKydb debug functions
void dKydb_dungeonlight_draw() {}
void dKydb_HIO_debug_Wind() {}
void dKydb_efplight_monitor() {}
void dKydb_plight_monitor() {}
void dKydb_winddisp_draw() {}
void dKydb_HIO_winddebug_draw() {}

// dDebugPad_c stub
class dDebugPad_c {
public:
    static void Enable(int);
    static void Trigger();
};

void dDebugPad_c::Enable(int) {}
void dDebugPad_c::Trigger() {}

// dMap_HIO_c stub
class dMap_HIO_c {
public:
    static void* l_listData;
};

void* dMap_HIO_c::l_listData = nullptr;

// dMfm_HIO_prm_res_dst_s stub
class dMfm_HIO_prm_res_dst_s {
public:
    static void* m_res;
};

void* dMfm_HIO_prm_res_dst_s::m_res = nullptr;

// dMenu_FmapMap_c stub
class dMenu_FmapMap_c {
public:
    static void* mMySelfPointer;
};

void* dMenu_FmapMap_c::mMySelfPointer = nullptr;

// Additional dKydb functions
void dKydb_color_HIO_update() {}
void dKydb_HIO_debug_draw() {}
void dKydb_HIO_debug_TVdsp(float, float, int, int, unsigned short) {}
void dKydb_HIO_kcolor_debug(unsigned char*, unsigned char*, unsigned char*, unsigned char*) {}
void dKydb_HIO_vrbox_debug(unsigned char*, unsigned char*, unsigned char*, unsigned char*) {}
void dKydb_timedisp() {}
void dKydb_vrbox_HIO_update() {}

// dEvM_HIO_c stub
class dEvM_HIO_c {
public:
    dEvM_HIO_c();
    virtual ~dEvM_HIO_c();
    void setDebugCameraData(void*);
};
dEvM_HIO_c::dEvM_HIO_c() {}
dEvM_HIO_c::~dEvM_HIO_c() {}
void dEvM_HIO_c::setDebugCameraData(void*) {}

// dBgS_HIO stub
class dBgS_HIO {
public:
    dBgS_HIO();
    virtual ~dBgS_HIO();
};
dBgS_HIO::dBgS_HIO() {}
dBgS_HIO::~dBgS_HIO() {}
