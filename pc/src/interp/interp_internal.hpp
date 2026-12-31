#pragma once

#include "cr/interp/interp.hpp"

#include "xform.hpp"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_camera_mng.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_mtx.h"
#include <JSystem/J3DGraphAnimator/J3DModel.h>
#include <JSystem/J3DGraphAnimator/J3DModelData.h>
#include <JSystem/J3DGraphAnimator/J3DMtxBuffer.h>
#include <JSystem/J3DGraphBase/J3DMaterial.h>
#include <JSystem/J3DGraphBase/J3DSys.h>
#include <JSystem/J3DGraphBase/J3DTexture.h>
#include <JSystem/JParticle/JPAEmitter.h>
#include <JSystem/JParticle/JPAParticle.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cr::interp::detail {

constexpr uint32_t kInvalidTick = 0xFFFFFFFFu;
constexpr float kModelJumpDistSq = 1000.0f * 1000.0f;
constexpr float kModelMinQuatDot = 0.5f;
constexpr float kCameraJumpDist = 1000.0f;
constexpr float kCameraMinQuatDot = 0.92f;
constexpr float kCameraJumpFovy = 15.0f;

struct MaterialSnapshot {
    bool tevPresent[4] = {};
    s16 tev[4][4] = {};
    bool kPresent[4] = {};
    u8 k[4][4] = {};
    bool matPresent[2] = {};
    u8 mat[2][4] = {};
    bool lightsCaptured = false;
    bool ambPresent[2] = {};
    u8 amb[2][4] = {};
    J3DLightObj* lights[8] = {};
    J3DLightInfo lightInfo[8] = {};
    bool texMtxPresent[8] = {};
    float texMtx[8][12] = {};
};

struct JointBinding {
    J3DModel* pSrc;
    uint16_t srcJoint;
    uint16_t dstJoint;
};

struct ModelEntry {
    std::vector<JointBinding> bindings;
    uint32_t bindTick = kInvalidTick;
    std::vector<MaterialSnapshot> materials;
    std::vector<Xform> cur;
    std::vector<Xform> prev;
    float curScale[3] = {1.0f, 1.0f, 1.0f};
    float prevScale[3] = {1.0f, 1.0f, 1.0f};
    const void* modelData = nullptr;
    uint32_t curTick = kInvalidTick;
    uint32_t prevTick = kInvalidTick;
    uint32_t viewTick = kInvalidTick;
    uint32_t seenTick = 0;
    uint16_t jointNum = 0;
    uint16_t evlpNum = 0;
    bool poseOk = false;
    bool mainView = false;
    bool jump = false;
    uint32_t snapTick = kInvalidTick;
    const void* shapeA = nullptr;
    const void* shapeB = nullptr;
    std::vector<float> curPos;
    std::vector<float> prevPos;
    std::vector<float> curNrm;
    std::vector<float> prevNrm;
    uint32_t deformTick = kInvalidTick;
    uint32_t deformPrevTick = kInvalidTick;
    float deformFrame = -1.0f;
    float deformPrevFrame = -1.0f;
    bool deformSnap = false;
};

struct DeformBackup {
    J3DModel* pModel;
    void* pPos;
    void* pNrm;
};

constexpr float kMtxJumpDist = 300.0f;
constexpr float kWorldPosJumpDist = 1000.0f;
constexpr float kTexMtxJumpDist = 0.5f;
constexpr float kPaneTexMtxJumpDist = 0.1f;

constexpr float kPaneJumpDist = 200.0f;
constexpr float kPaneMatchDist = 80.0f;
constexpr float kPaneScaleSnapRatio = 0.02f;
constexpr float kExplicitDimsJumpDist = 400.0f;
constexpr float kExplicitSizeJumpRatio = 0.5f;
constexpr float kKeyedJumpDist = 1000.0f;
constexpr float kAnmMaxStep = 8.0f;
constexpr float kRibbonJumpDist = 300.0f;

template <size_t N>
struct Tracked {
    float prev[N];
    float cur[N];
    uint32_t tick = 0;
    bool hasPrev = false;
};

using MtxEntry = Tracked<12>;
using PaneEntry = Tracked<12>;

struct Mat12 {
    float m[12];
    float dims[2];
    uint32_t key;
};

struct ExplicitEntry {
    float cur[12];
    float prev[12];
    float dims[2] = {0.0f, 0.0f};
    float prevDims[2] = {0.0f, 0.0f};
    bool hasDims = false;
    bool hasPrev = false;
    uint32_t key = 0;
};

struct ExplicitFrame {
    uint32_t tick = kInvalidTick;
    std::vector<ExplicitEntry> cur;
    std::vector<Mat12> prev;
    std::vector<bool> claimed;
};

struct PaneSnap {
    uint32_t lockTick = kInvalidTick;
    uint32_t jumpTick = kInvalidTick;
    uint32_t skipTick = kInvalidTick;
    float jumpTrans = 0.0f;
    float jumpScale = 0.0f;
};
struct PanePolicy {
    float jumpTrans = 0.0f;
    float jumpScale = 0.0f;
    bool hasJump = false;
    bool lockPosition = false;
};
using SrtEntry = Tracked<5>;

template <size_t N>
bool advance(Tracked<N>& rEntry, const float* pData, uint32_t tick) {
    if (rEntry.tick != tick) {
        if (rEntry.tick + 1 == tick) {
            std::memcpy(rEntry.prev, rEntry.cur, sizeof(rEntry.prev));
            rEntry.hasPrev = true;
        } else {
            rEntry.hasPrev = false;
        }
        std::memcpy(rEntry.cur, pData, sizeof(rEntry.cur));
        rEntry.tick = tick;
    }

    return rEntry.hasPrev && std::memcmp(rEntry.cur, pData, sizeof(rEntry.cur)) == 0;
}

template <class Map>
void pruneStale(Map& rMap, uint32_t tick) {
    for (auto it = rMap.begin(); it != rMap.end();) {
        if (it->second.tick + 2 < tick) {
            it = rMap.erase(it);
        } else {
            ++it;
        }
    }
}

constexpr float kShadowMatchDist = 150.0f;
constexpr float kShadowJumpDist = 300.0f;
constexpr float kShadowLightMinDot = 0.5f;

struct ShadowEntry {
    float world[12];
    float prevWorld[12];
    bool hasPrev = false;
};

struct ShadowFrame {
    std::vector<ShadowEntry> entries;
    std::vector<bool> claimed;
    std::unordered_map<const void*, size_t> index;
    uint32_t tick = kInvalidTick;
};

struct CameraPose {
    Xform world;
    float fovy = 0.0f;
};

struct CameraState {
    const camera_process_class* cam = nullptr;
    CameraPose cur;
    CameraPose prev;
    uint32_t curTick = kInvalidTick;
    bool curValid = false;
    bool prevValid = false;
    bool cut = false;
};

struct TexMtxBackup {
    J3DTexMtx* pTexMtx;
    float mtx[12];
};

struct InfoBackup {
    J3DTexMtxInfo* pInfo;
    J3DTextureSRTInfo srt;
    float effect[16];
};

struct LightBackup {
    J3DLightInfo* pInfo;
    Vec position;
    Vec direction;
};

struct LightSlotBackup {
    J3DColorBlock* pBlock;
    u32 slot;
    J3DLightObj* pLight;
};

struct LightInfoBackup {
    J3DLightInfo* pInfo;
    J3DLightInfo info;
};

struct ColorBackup {
    void* pColor;
    bool wide;
    s16 value[4];
};

struct TrimState {
    float prevTop = 0.0f;
    float prevBottom = 0.0f;
    float curTop = 0.0f;
    float curBottom = 0.0f;
    uint32_t curTick = kInvalidTick;
    bool curValid = false;
    bool prevValid = false;
    bool applied = false;
    float backupTop = 0.0f;
    float backupHeight = 0.0f;
};

struct CameraBackup {
    Mtx viewMtx;
    Mtx invViewMtx;
    Mtx viewMtxNoTrans;
    Mtx44 projMtx;
    Mtx44 projViewMtx;
    Mtx sysViewMtx;
    cXyz eye;
    cXyz center;
    f32 fovy;
};

struct ModelState {
    std::unordered_map<J3DModel*, ModelEntry> entries;
    std::vector<J3DModel*> viewed;
    std::vector<J3DModel*> posed;
    std::vector<DeformBackup> deformed;
    bool item3D = false;
};

struct CameraData {
    CameraState track;
    CameraBackup backup;
    TrimState trim;
    bool applied = false;
};

struct MatrixState {
    std::unordered_map<const void*, MtxEntry> tracked;
    ShadowFrame shadowCur[2];
    ShadowFrame shadowPrev[2];
    bool suppressed = false;
};

struct DisplayListBackup {
    J3DDisplayListObj* pObj;
    void* pBuffer;
    u32 size;
    std::vector<u8> bytes;
};

struct TexMtxState {
    std::unordered_map<const void*, SrtEntry> srts;
    std::vector<DisplayListBackup> dlBackups;
    std::vector<TexMtxBackup> backups;
    std::vector<InfoBackup> infoBackups;
    std::unordered_set<const void*> waterMtx;
    std::unordered_map<const void*, Tracked<4>> colors;
    std::vector<ColorBackup> colorBackups;
    std::vector<LightBackup> lightBackups;
    std::vector<LightSlotBackup> lightSlotBackups;
    std::vector<LightInfoBackup> lightInfoBackups;
    std::unordered_set<const void*> lightsApplied;
    std::unordered_set<const void*> lightInfoSaved;
    std::unordered_set<const void*> texMtxSaved;
};

struct PaneState {
    std::unordered_map<uint64_t, PaneEntry> local;
    std::unordered_map<const void*, PaneSnap> snaps;
    std::unordered_map<const void*, PanePolicy> policies;
    std::unordered_map<uint64_t, Tracked<1>> anm;
    std::unordered_map<const void*, uint8_t> anmCalls;
    std::unordered_map<const void*, uint8_t> calls;
    std::unordered_map<const void*, uint8_t> localCalls;
    std::unordered_map<const void*, ExplicitFrame> explicitFrames;
    float pendingDims[2] = {0.0f, 0.0f};
    bool pendingDimsValid = false;
    uint32_t pendingKey = 0;
    uint32_t scope = 0;
    float outDims[2] = {0.0f, 0.0f};
    bool outDimsValid = false;
    std::unordered_map<uint64_t, Tracked<4>> sequenced;
    uint8_t sequenceCalls[8] = {};
};

struct ParticleTrack {
    float prev[3] = {};
    float cur[3] = {};
    s16 age = 0;
    uint32_t tick = 0;
    bool hasPrev = false;
    bool frozen = false;
};

constexpr float kParticleJumpDist = 200.0f;
constexpr float kEmitterRotMinDot = 0.8f;

struct DrawSnapshot {
    std::vector<unsigned char> bytes;
    uint32_t tick = 0;
};

struct DrawStateStore {
    std::unordered_map<uint64_t, DrawSnapshot> snaps;
    std::unordered_map<const void*, uint8_t> calls;
};

struct EffectState {
    std::unordered_map<const void*, ParticleTrack> particles;
    std::unordered_map<const void*, Tracked<3>> emitters;
    std::unordered_map<const void*, Tracked<3>> shadowLights;
    std::unordered_map<const void*, Tracked<12>> emitterRots;
    std::vector<std::pair<JPABaseEmitter*, std::array<float, 12>>> shiftedRots;
    std::deque<std::vector<unsigned char>> scratch;
    std::vector<std::pair<JPABaseParticle*, JGeometry::TVec3<f32>>> shifted;
};

struct State {
    unsigned pendingTicks = 0;
    unsigned drawTicks = 0;
    std::atomic<bool> enabled{false};
    std::atomic<bool> wanted{false};
    bool inDraw = false;
    bool replay = false;
    bool drawing = false;
    uint32_t tick = 0;
    uint32_t syncLastTick = 0;
    float drawAlpha = 1.0f;
    ModelState model;
    CameraData camera;
    MatrixState matrix;
    TexMtxState tex;
    PaneState pane;
    EffectState fx;
    DrawStateStore drawState;
};

State& state();

camera_process_class* findCamera();
bool isMainView(camera_process_class* pCamera);

bool beginCameraDraw(State& rState, float alpha);
void endCameraDraw(State& rState);
void captureCameraTick(State& rState);
void captureTrimTick(State& rState);
void beginTrimDraw(State& rState, float alpha);
void endTrimDraw(State& rState);

void pruneModels(State& rState);
void applyModelsForDraw(State& rState, bool cameraInterp, float alpha);
void restoreModels(State& rState);

const float* resolveTracked(State& rState, const void* pKey, const float* pData, float jumpDist, float distScale, float* pScratch);
const float* resolveTexMtxKeyed(const void* pKey, const float* pMtx, float* pScratch, bool strict, bool periodic);

inline const void* ownerKey(const void* pOwner, const void* pData) {
    return reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(pOwner) * 1469598103ull + reinterpret_cast<uintptr_t>(pData));
}

void captureMaterials(J3DModel* pModel, std::vector<MaterialSnapshot>& rOut);
void applyInterpolatedTexMtx(State& rState, J3DModel* pModel, const std::vector<MaterialSnapshot>& rSnapshot, camera_process_class* pCamera, bool mainView);
void restoreTexMtx(State& rState);

}  // namespace cr::interp::detail
