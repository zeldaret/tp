#include "d/actor/d_a_movie_player.h"

#include "d/d_com_inf_game.h"
#include "d/d_drawlist.h"
#include "dolphin/gx.h"
#include "f_op/f_op_actor_mng.h"
#include "JSystem/JAudio2/JASAiCtrl.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_mtx.h"

#include "cr/utility/log.hpp"
#include "rainfall/heap_diag.h"

#include <rainfall/movie/thp_player.h>
#include <rainfall/render/texture/texture_cache.h>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <stdio.h>
#include <string.h>
#include <thread>
#include <vector>

extern "C" const char* DVDGetRoot();

CR_FILENAME_LOGGER();

#define AUDIO_CB_MAX_FRAMES 1024
#define VIDEO_QUEUE_DEPTH   16
#define PREBUFFER_FRAMES    5

namespace {

void tileRgbaToGx(const u8* src, u8* dst, int width, int height) {
    int tilesX = (width  + 3) / 4;
    int tilesY = (height + 3) / 4;
    for (int ty = 0; ty < tilesY; ++ty) {
        for (int tx = 0; tx < tilesX; ++tx) {
            u8* ar = dst;
            u8* gb = dst + 32;
            for (int py = 0; py < 4; ++py) {
                for (int px = 0; px < 4; ++px) {
                    int x = tx * 4 + px;
                    int y = ty * 4 + py;
                    int i = py * 4 + px;
                    if (x < width && y < height) {
                        const u8* p = src + (y * width + x) * 4;
                        ar[i * 2 + 0] = p[3];
                        ar[i * 2 + 1] = p[0];
                        gb[i * 2 + 0] = p[1];
                        gb[i * 2 + 1] = p[2];
                    } else {
                        ar[i * 2 + 0] = 0;
                        ar[i * 2 + 1] = 0;
                        gb[i * 2 + 0] = 0;
                        gb[i * 2 + 1] = 0;
                    }
                }
            }
            dst += 64;
        }
    }
}

class MovieSession {
public:
    ~MovieSession() { stop(); }

    bool start(int demoNo, int movieNo) {
        stop();

        char path[512];
        snprintf(path, sizeof(path),
                 "%s/files/Movie/demo_movie%02d_%02d.thp",
                 DVDGetRoot(), demoNo, movieNo);

        DEBUG_LOG_INFO("[daMP-pc] opening {}", path);
        if (!mPlayer.open(path)) {
            LOG_ERROR("[daMP-pc] failed to open {}", path);
            return false;
        }
        DEBUG_LOG_INFO("[daMP-pc] opened {}x{} audio={} sr={} fps={:.3f}",
                 mPlayer.width(), mPlayer.height(),
                 mPlayer.hasAudio() ? "yes" : "no",
                 mPlayer.audioSampleRate(),
                 mPlayer.frameRate());

        mFrameIntervalUs = (u64)(1.0e6 / mPlayer.frameRate());
        mNextFrameTimeUs = 0;

        u32 bytes = (u32)mPlayer.width() * mPlayer.height() * 4;
        for (int i = 0; i < VIDEO_QUEUE_DEPTH; ++i) {
            mSlotBufs[i].assign(bytes, 0);
            mFree.push_back(i);
        }
        mReady.clear();
        mDisp[0].assign(bytes, 0);
        mDisp[1].assign(bytes, 0);
        mActiveDisp  = 0;
        mFinished    = false;
        mFirstFrame  = false;
        mWorkerDone  = false;
        mStop        = false;

        mWorker = std::thread(&MovieSession::workerLoop, this);

        if (mPlayer.hasAudio()) {
            std::unique_lock<std::mutex> lk(mMtx);
            mCvReady.wait_for(lk, std::chrono::milliseconds(500),
                              [&]{ return mWorkerDone || (int)mReady.size() >= PREBUFFER_FRAMES; });
            JASDriver::registerMixCallback(&MovieSession::audioCallback, MIX_MODE_INTERLEAVE);
            mAudioRegistered = true;
        }
        return true;
    }

    void stop() {
        if (mAudioRegistered) {
            JASDriver::registerMixCallback(nullptr, MIX_MODE_MONO);
            mAudioRegistered = false;
        }
        if (mWorker.joinable()) {
            {
                std::lock_guard<std::mutex> lk(mMtx);
                mStop = true;
            }
            mCvFree.notify_all();
            mWorker.join();
        }
        mPlayer.close();
        for (int i = 0; i < VIDEO_QUEUE_DEPTH; ++i) mSlotBufs[i].clear();
        mDisp[0].clear();
        mDisp[1].clear();
        mActiveDisp  = 0;
        mFree.clear();
        mReady.clear();
        mFinished    = false;
        mFirstFrame  = false;
        mWorkerDone  = false;
        mStop        = false;
    }

    void pump() {
        if (mFinished) return;

        u64 nowUs = (u64)std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        if (mNextFrameTimeUs == 0) mNextFrameTimeUs = nowUs;
        if (nowUs < mNextFrameTimeUs) {
            std::lock_guard<std::mutex> lk(mMtx);
            if (mWorkerDone && mReady.empty()) mFinished = true;
            return;
        }

        int slot = -1;
        {
            std::unique_lock<std::mutex> lk(mMtx);
            if (!mReady.empty()) {
                slot = mReady.front();
                mReady.pop_front();
            }
            if (mWorkerDone && mReady.empty() && slot < 0) {
                mFinished = true;
            }
        }
        if (slot < 0) return;

        mNextFrameTimeUs += mFrameIntervalUs;
        if (mNextFrameTimeUs + mFrameIntervalUs < nowUs) {
            mNextFrameTimeUs = nowUs;
        }

        int next = mActiveDisp ^ 1;
        memcpy(mDisp[next].data(), mSlotBufs[slot].data(), mDisp[next].size());
        uintptr_t bufStart = (uintptr_t)mDisp[next].data();
        g_rfTextureCache.invalidateRange(bufStart, bufStart + mDisp[next].size());
        mActiveDisp = next;
        mFirstFrame = true;

        std::lock_guard<std::mutex> lk(mMtx);
        mFree.push_back(slot);
        mCvFree.notify_one();
    }

    bool hasFrame() const { return mFirstFrame; }
    bool finished() const { return mFinished; }

    int width()  const { return mPlayer.width(); }
    int height() const { return mPlayer.height(); }
    u8* tile()         { return mFirstFrame ? mDisp[mActiveDisp].data() : nullptr; }

    rainfall::ThpPlayer mPlayer;

private:
    void workerLoop() {
        while (true) {
            int slot;
            {
                std::unique_lock<std::mutex> lk(mMtx);
                mCvFree.wait(lk, [&]{ return mStop || !mFree.empty(); });
                if (mStop) return;
                slot = mFree.front();
                mFree.pop_front();
            }

            if (!mPlayer.decodeNextFrame()) {
                std::lock_guard<std::mutex> lk(mMtx);
                mFree.push_back(slot);
                mWorkerDone = true;
                mCvReady.notify_all();
                return;
            }

            tileRgbaToGx(mPlayer.rgba(), mSlotBufs[slot].data(),
                         mPlayer.width(), mPlayer.height());

            std::lock_guard<std::mutex> lk(mMtx);
            mReady.push_back(slot);
            mCvReady.notify_all();
        }
    }

    static s16* audioCallback(s32 numStereoFrames);

    std::vector<u8> mSlotBufs[VIDEO_QUEUE_DEPTH];
    std::deque<int> mFree;
    std::deque<int> mReady;

    std::vector<u8> mDisp[2];
    int             mActiveDisp = 0;

    std::thread             mWorker;
    std::mutex              mMtx;
    std::condition_variable mCvFree;
    std::condition_variable mCvReady;
    bool                    mStop       = false;
    bool                    mWorkerDone = false;

    bool mAudioRegistered = false;
    bool mFinished        = false;
    bool mFirstFrame      = false;

    u64 mFrameIntervalUs = 33333;
    u64 mNextFrameTimeUs = 0;
};

MovieSession g_session;

s16* MovieSession::audioCallback(s32 numStereoFrames) {
    if (numStereoFrames <= 0) return nullptr;
    if (numStereoFrames > AUDIO_CB_MAX_FRAMES) numStereoFrames = AUDIO_CB_MAX_FRAMES;

    static thread_local s16 scratch[AUDIO_CB_MAX_FRAMES * 2];

    int got = g_session.mPlayer.popAudio(scratch, numStereoFrames);
    if (got <= 0) return nullptr;
    if (got < numStereoFrames) {
        memset(scratch + got * 2, 0, (numStereoFrames - got) * 2 * sizeof(s16));
    }
    return scratch;
}

class MovieDlst : public dDlst_base_c {
public:
    void draw() override {
        if (!g_session.hasFrame()) return;

        GXTexObj texObj;
        GXInitTexObj(&texObj,
                     g_session.tile(),
                     (u16)g_session.width(),
                     (u16)g_session.height(),
                     GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXLoadTexObj(&texObj, GX_TEXMAP0);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS,  GX_POS_XY, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS,  GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

        GXSetNumChans(0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);

        GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_SET);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetClipMode(GX_CLIP_DISABLE);
        GXLoadPosMtxImm(cMtx_getIdentity(), GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);

        f32 w = (f32)g_session.width();
        f32 h = (f32)g_session.height();
        f32 dstX = (FB_WIDTH_BASE - w) * 0.5f;
        f32 dstY = (FB_HEIGHT_BASE - h) * 0.5f;
        f32 dstR = dstX + w;
        f32 dstB = dstY + h;

        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition2f32(dstX, dstY); GXTexCoord2f32(0.0f, 0.0f);
            GXPosition2f32(dstR, dstY); GXTexCoord2f32(1.0f, 0.0f);
            GXPosition2f32(dstR, dstB); GXTexCoord2f32(1.0f, 1.0f);
            GXPosition2f32(dstX, dstB); GXTexCoord2f32(0.0f, 1.0f);
        GXEnd();
    }
};

MovieDlst g_dlst;

u32  daMP_PC_GetMovieRestFrame()      { return 0; }
void daMP_PC_SetPercentMovieVolume(f32) {}
u32  daMP_PC_THPPlayerGetTotalFrame() { return 0; }
int  daMP_PC_THPPlayerPlay()          { return 1; }
void daMP_PC_THPPlayerStop()          {}
int  daMP_PC_THPPlayerPause()         { return 0; }

bool g_resetRequested = false;

}

int daMP_c::daMP_c_Get_arg_demoNo() {
    int fromParam = (fopAcM_GetParam(this) >> 7) & 0x7F;
    if (fromParam != 0) return fromParam;
    int fromArg = (u8)this->argument;
    if (fromArg > 0 && fromArg <= 99) return fromArg;
    return fromParam;
}

int daMP_c::daMP_c_Get_arg_movieNo() {
    return fopAcM_GetParam(this) & 0x7F;
}

int daMP_c::daMP_c_Init() {
    JUT_ASSERT(0, m_myObj == NULL);

    g_resetRequested = false;
    g_session.start(daMP_c_Get_arg_demoNo(), daMP_c_Get_arg_movieNo());

    mpGetMovieRestFrame  = daMP_PC_GetMovieRestFrame;
    mpSetPercentMovieVol = daMP_PC_SetPercentMovieVolume;
    mpTHPGetTotalFrame   = daMP_PC_THPPlayerGetTotalFrame;
    mpTHPPlay            = daMP_PC_THPPlayerPlay;
    mpTHPStop            = daMP_PC_THPPlayerStop;
    mpTHPPause           = daMP_PC_THPPlayerPause;

    m_myObj = this;
    return cPhs_COMPLEATE_e;
}

int daMP_c::daMP_c_Finish() {
    g_session.stop();
    m_myObj = NULL;
    return 1;
}

int daMP_c::daMP_c_Main() {
    g_session.pump();

    bool skipped = mDoCPd_c::getTrigStart(PAD_1) != 0;
    if (!g_resetRequested && (g_session.finished() || skipped)) {
        LOG_INFO("[daMP-pc] {}", skipped ? "skipped via START" : "finished");
        g_resetRequested = true;
        mDoRst::onReset();
    }
    return 1;
}

int daMP_c::daMP_c_Draw() {
    dComIfGd_set2DOpa(&g_dlst);
    return 1;
}

int daMP_c::daMP_c_Callback_Init(fopAc_ac_c* i_this) {
    fopAcM_ct(i_this, daMP_c);
    return ((daMP_c*)i_this)->daMP_c_Init();
}

int daMP_c::daMP_c_Callback_Finish(daMP_c* i_this) {
    return i_this->daMP_c_Finish();
}

int daMP_c::daMP_c_Callback_Main(daMP_c* i_this) {
    return i_this->daMP_c_Main();
}

int daMP_c::daMP_c_Callback_Draw(daMP_c* i_this) {
    return i_this->daMP_c_Draw();
}

namespace {

int daMP_PC_Callback_Dummy(daMP_c*) {
    return 1;
}

}

static actor_method_class daMP_METHODS = {
    (process_method_func)daMP_c::daMP_c_Callback_Init,
    (process_method_func)daMP_c::daMP_c_Callback_Finish,
    (process_method_func)daMP_c::daMP_c_Callback_Main,
    (process_method_func)daMP_PC_Callback_Dummy,
    (process_method_func)daMP_c::daMP_c_Callback_Draw,
};

actor_process_profile_definition g_profile_MOVIE_PLAYER = {
    fpcLy_CURRENT_e,
    7,
    fpcPi_CURRENT_e,
    fpcNm_MOVIE_PLAYER_e,
    &g_fpcLf_Method.base,
    sizeof(daMP_c),
    0,
    0,
    &g_fopAc_Method.base,
    9,
    &daMP_METHODS,
    0x0006C000,
    fopAc_ACTOR_e,
    fopAc_CULLBOX_CUSTOM_e,
};
