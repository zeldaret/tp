#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "dolphin/types.h"

#ifdef __SWITCH__
#include <switch.h>
#endif

#include "dolphin/os.h"
#include "JSystem/JAudio2/JASDSPInterface.h"
#include "JSystem/JAudio2/JASDriverIF.h"

extern "C" bool pcMirrorModeIsActive(void);

static constexpr u32 PC_DSP_MAX_SUBFRAMES = 10;
static constexpr u32 PC_DSP_MAX_SAMPLES = PC_DSP_MAX_SUBFRAMES * 80;
static constexpr size_t PC_DSP_MAX_WAVE_BYTES = 64 * 1024 * 1024;

static const s16 g_adpcmCoef[16][2] = {
    {0x0000, 0x0000},
    {0x0800, 0x0000},
    {0x0000, 0x0800},
    {0x0400, 0x0400},
    {0x1000, (s16)0xF800},
    {0x0E00, (s16)0xFA00},
    {0x0C00, (s16)0xFC00},
    {0x1200, (s16)0xF600},
    {0x1068, (s16)0xF738},
    {0x12C0, (s16)0xF704},
    {0x1400, (s16)0xF400},
    {0x0800, (s16)0xF800},
    {0x0400, (s16)0xFC00},
    {(s16)0xFC00, 0x0400},
    {(s16)0xFC00, 0x0000},
    {(s16)0xF800, 0x0000},
};

struct PCDspVoice {
    s32 yn1;
    s32 yn2;
    u32 samplePos;
    s32 lastBlockIdx;
    s16 decodedBlock[16];
    bool active;
    s16 firHistory[8];
    int firPos;
    s32 iirState;
    s32 lastVolL;
    s32 lastVolR;
    s32 lastVolL0;
    s32 lastVolR0;
    s32 lastVolL1;
    s32 lastVolR1;
    s16 prevSample;
};

struct PCFxState {
    s32 writePos;
};

static PCFxState g_fxState[4];

static JASDsp::TChannel g_channelSnapshot[JASDsp::DSP_CHANNEL_COUNT];
static JASDsp::FxBuf g_fxBufSnapshot[4];
static bool g_hasFxSnapshot = false;

static PCDspVoice g_dspVoices[JASDsp::DSP_CHANNEL_COUNT];
static f32 g_baseMixerLevel = 1.0f;
static bool g_dspBooted = false;
static bool g_reverbEnabled = true;

static s32 g_fxSendPeak[4];

static s32 g_voiceFxMaxVol = 0;
static s32 g_voiceFxCount  = 0;
static s32 g_oscVoiceCount = 0;

extern "C" {
bool PC_GetReverbEnabled() { return g_reverbEnabled; }
void PC_SetReverbEnabled(bool v) { g_reverbEnabled = v; }
void PC_GetFxSendPeaks(s32 out[4]) {
    for (int i = 0; i < 4; i++) out[i] = g_fxSendPeak[i];
}
void PC_GetVoiceFxStats(s32* maxVol, s32* count) {
    *maxVol = g_voiceFxMaxVol;
    *count  = g_voiceFxCount;
}
void PC_GetOscStats(s32* count) {
    *count = g_oscVoiceCount;
}
}

struct MixerEntry {
    u16 busConnect;
    s16 targetVol;
    s16 currentVol;
    u16 fadeCtrl;
};

static inline MixerEntry* getMixerEntry(JASDsp::TChannel* ch, int bus) {
    return (MixerEntry*)((u8*)ch + 0x010 + bus * sizeof(MixerEntry));
}

static const u16 kBusConnectTable[12] = {
    0x0000, 0x0D00, 0x0D60, 0x0DC0, 0x0E20, 0x0E80,
    0x0EE0, 0x0CA0, 0x0F40, 0x0FA0, 0x0B00, 0x09A0,
};

static bool pcDspIsReadableRange(const void* ptr, size_t len) {
    if (!ptr || len == 0) return false;

    const uintptr_t start = (uintptr_t)ptr;
    if (start < 0x10000) return false;

#ifdef __SWITCH__
    const uintptr_t end = start + len;
    if (end < start) return false;

    uintptr_t current = start;
    while (current < end) {
        MemoryInfo meminfo = {};
        u32 pageinfo = 0;
        Result rc = svcQueryMemory(&meminfo, &pageinfo, current);
        if (R_FAILED(rc) || current < meminfo.addr || (meminfo.perm & Perm_R) == 0) {
            return false;
        }

        const uintptr_t regionEnd = (uintptr_t)(meminfo.addr + meminfo.size);
        if (regionEnd <= current) return false;
        current = regionEnd;
    }
#endif

    return true;
}

static bool pcDspGetWaveByteCount(const JASDsp::TChannel* channel, size_t* outBytes) {
    if (!channel || !outBytes) return false;

    const u64 totalWaveSamples = channel->mEndSample;
    const u32 bytesPerBlock = channel->mBytesPerBlock;
    if (totalWaveSamples == 0) return false;

    u64 bytes = 0;
    if (bytesPerBlock == 9 && channel->mSamplesPerBlock == 16) {
        bytes = ((totalWaveSamples + 15) / 16) * 9;
    } else if (bytesPerBlock == 2) {
        bytes = totalWaveSamples * 2;
    } else if (bytesPerBlock == 1) {
        bytes = totalWaveSamples;
    } else {
        return false;
    }

    if (bytes == 0 || bytes > PC_DSP_MAX_WAVE_BYTES) return false;
    *outBytes = (size_t)bytes;
    return true;
}

static void pcDspDeactivateVoice(JASDsp::TChannel* channel, PCDspVoice* voice, bool finished) {
    if (channel) {
        channel->mIsActive = 0;
        if (finished) {
            channel->mIsFinished = 1;
        }
    }
    if (voice) {
        voice->active = false;
        voice->lastBlockIdx = -1;
    }
}

static void decodeADPCMBlockPC(const u8* src, s16* dst, s32* yn1, s32* yn2) {
    u8 header = src[0];

    int scale = (header >> 4) & 0xF;
    int coefIdx = header & 0xF;

    s32 c1 = g_adpcmCoef[coefIdx][0];
    s32 c2 = g_adpcmCoef[coefIdx][1];
    s32 delta = 1 << scale;

    for (int i = 0; i < 8; i++) {
        u8 byte = src[1 + i];

        s32 nibHi = (byte >> 4) & 0xF;
        if (nibHi >= 8) nibHi -= 16;

        s32 sample = (delta * nibHi) + ((c1 * (*yn1) + c2 * (*yn2)) >> 11);
        if (sample > 32767) sample = 32767;
        if (sample < -32768) sample = -32768;
        *yn2 = *yn1;
        *yn1 = sample;
        dst[i * 2] = (s16)sample;

        s32 nibLo = byte & 0xF;
        if (nibLo >= 8) nibLo -= 16;

        sample = (delta * nibLo) + ((c1 * (*yn1) + c2 * (*yn2)) >> 11);
        if (sample > 32767) sample = 32767;
        if (sample < -32768) sample = -32768;
        *yn2 = *yn1;
        *yn1 = sample;
        dst[i * 2 + 1] = (s16)sample;
    }
}

static inline s32 clampS16(s32 val) {
    if (val > 32767) return 32767;
    if (val < -32768) return -32768;
    return val;
}

extern "C" {

int Dsp_Running_Check() {
    return g_dspBooted ? 1 : 0;
}

int Dsp_Running_Start() {
    g_dspBooted = true;
    return 1;
}

}

void DspBoot(void (*callback)(void*)) {
    g_dspBooted = true;
    memset(g_dspVoices, 0, sizeof(g_dspVoices));
    memset(g_fxState, 0, sizeof(g_fxState));
    for (int i = 0; i < JASDsp::DSP_CHANNEL_COUNT; i++) {
        g_dspVoices[i].lastBlockIdx = -1;
    }
    if (callback) {
        callback(nullptr);
    }
}

int DSPSendCommands2(u32* commands, u32 numCommands, void (*callback)(u16)) {
    (void)commands;
    (void)numCommands;
    // On PC, we process audio immediately in DsyncFrame2ch, so signal completion right away
    if (callback) {
        callback(0);
    }
    return 0;
}

void DSPReleaseHalt2(u32 msg) {
    (void)msg;
}

void DsetupTable(u32 numChannels, uintptr_t channelBuf, uintptr_t resFilter, uintptr_t adpcmFilter, uintptr_t fxBuf) {
    (void)numChannels;
    (void)channelBuf;
    (void)resFilter;
    (void)adpcmFilter;
    (void)fxBuf;
}

void DsetMixerLevel(f32 level) {
    g_baseMixerLevel = level;
}

void DspFinishWork(u16 param_0) {
    (void)param_0;
}

static bool decodeBlocksUpTo(PCDspVoice* voice, const u8* waveData, s32 targetBlockIdx) {
    if (voice->lastBlockIdx < 0) {
        voice->prevSample = 0;
        for (s32 b = 0; b <= targetBlockIdx; b++) {
            const u8* blockData = waveData + b * 9;
            if (!pcDspIsReadableRange(blockData, 9)) return false;
            if (b > 0) voice->prevSample = voice->decodedBlock[15];
            decodeADPCMBlockPC(blockData, voice->decodedBlock, &voice->yn1, &voice->yn2);
        }
    } else if (targetBlockIdx > voice->lastBlockIdx) {
        for (s32 b = voice->lastBlockIdx + 1; b <= targetBlockIdx; b++) {
            const u8* blockData = waveData + b * 9;
            if (!pcDspIsReadableRange(blockData, 9)) return false;
            voice->prevSample = voice->decodedBlock[15];
            decodeADPCMBlockPC(blockData, voice->decodedBlock, &voice->yn1, &voice->yn2);
        }
    }
    voice->lastBlockIdx = targetBlockIdx;
    return true;
}

static inline s32 applyFIR(const s16* params, s16* history, int& pos, s32 sample) {
    history[pos] = (s16)clampS16(sample);
    s32 out = 0;
    for (int k = 0; k < 8; k++) {
        out += (s32)params[k] * (s32)history[(pos - k + 8) & 7];
    }
    pos = (pos + 1) & 7;
    return out >> 15;
}

static inline s32 applyIIR(const s16* params, s32& state, s32 sample) {
    s32 alpha = params[4];
    s32 filtered = sample + ((alpha * (state - sample)) >> 15);
    filtered = clampS16(filtered);
    state = filtered;
    return filtered;
}

static inline bool pcFxLineActive(const JASDsp::FxBuf* f) {
    return f->field_0x0 && f->field_0x4 && f->field_0x2 != 0;
}

static int pcFxAutoBase() {
    if (!g_reverbEnabled || !g_hasFxSnapshot) return -1;
    if (pcFxLineActive(&g_fxBufSnapshot[0]) || pcFxLineActive(&g_fxBufSnapshot[1])) return 0;
    if (pcFxLineActive(&g_fxBufSnapshot[2]) || pcFxLineActive(&g_fxBufSnapshot[3])) return 2;
    return -1;
}

static inline void pcPanGains(u8 pan, f32* gl, f32* gr) {
    f32 p = (f32)pan / 127.0f;
    if (p > 1.0f) p = 1.0f;
    if (JASDriver::getOutputMode() == JAS_OUTPUT_MONO) {
        *gl = 1.0f - p;
        *gr = p;
    } else {
        *gl = sinf((1.0f - p) * 1.57079632679f);
        *gr = sinf(p * 1.57079632679f);
    }
}

static inline void pcResampleTaps(u32 frac, s32 taps[4]) {
    u32 phase = (frac >> 6) & 63;
    u32 a = JASDsp::DSPRES_FILTER[phase * 2];
    u32 b = JASDsp::DSPRES_FILTER[phase * 2 + 1];
    taps[0] = (s16)(a >> 16);
    taps[1] = (s16)(a & 0xFFFF);
    taps[2] = (s16)(b >> 16);
    taps[3] = (s16)(b & 0xFFFF);
}

static void mixChannelADPCM(JASDsp::TChannel* channel, const JASDsp::TChannel* snapshot,
                            PCDspVoice* voice,
                            s32* accumL, s32* accumR,
                            s32* fxSendL0, s32* fxSendR0,
                            s32* fxSendL1, s32* fxSendR1,
                            u32 totalSamples) {
    if (!snapshot) {
        return;
    }

    const JASDsp::TChannel& channelState = *snapshot;

    if (!channelState.mIsActive || channelState.mForcedStop) {
        if (voice->active) {
            voice->active = false;
            voice->lastBlockIdx = -1;
        }
        if (channelState.mForcedStop) {
            channel->mForcedStop = 0;
            channel->mIsActive = 0;
            channel->mIsFinished = 1;
        }
        return;
    }

    if (channelState.mPauseFlag) return;

    if (!voice->active || channelState.field_0x008) {
        voice->active = true;
        voice->yn1 = channelState.mpLast;
        voice->yn2 = channelState.mpPenult;
        voice->samplePos = channelState.field_0x10c << 12;
        voice->lastBlockIdx = -1;
        channel->field_0x008 = 0;
        voice->lastVolL = 0;
        voice->lastVolR = 0;
        voice->lastVolL0 = 0;
        voice->lastVolR0 = 0;
        voice->lastVolL1 = 0;
        voice->lastVolR1 = 0;
        voice->prevSample = 0;
        memset(voice->firHistory, 0, sizeof(voice->firHistory));
        voice->firPos = 0;
        voice->iirState = 0;
    }

    u8* waveData = (u8*)channelState.mWaveAramAddress;

    if (!waveData) {
        u16 pitch = channelState.mPitch;
        if (pitch == 0) return;

        s32 volL = 0, volR = 0, volFxL0 = 0, volFxR0 = 0, volFxL1 = 0, volFxR1 = 0;
        if (channelState.mAutoMixerBeenSet) {
            u16 autoVol = channelState.mAutoMixerVolume;
            u8 pan      = (channelState.mAutoMixerPanDolby >> 8) & 0xFF;
            u8 fxmix    = (channelState.mAutoMixerFxMix >> 8) & 0xFF;
            int fxBase = pcFxAutoBase();
            if (fxBase < 0) fxmix = 0;
            s32 fxVol  = fxmix ? (s32)autoVol * fxmix / 127 : 0;
            f32 gl, gr;
            pcPanGains(pan, &gl, &gr);
            volL    = (s32)(autoVol * gl);
            volR    = (s32)(autoVol * gr);
            if (fxBase == 2) {
                volFxL1 = (s32)(fxVol * gl);
                volFxR1 = (s32)(fxVol * gr);
            } else {
                volFxL0 = (s32)(fxVol * gl);
                volFxR0 = (s32)(fxVol * gr);
            }
        }

        u16 oscType = channelState.mBytesPerBlock;
        u32 pos = voice->samplePos;
        for (u32 i = 0; i < totalSamples; i++) {
            s32 sample;
            switch (oscType) {
            case 1:
                sample = (s16)(u16)(pos & 0xFFFF);
                pos += pitch >> 1;
                break;
            case 3:
                sample = ((pos >> 16) & 3) ? -16384 : 16384;
                pos += (u32)pitch << 1;
                break;
            case 4:
            case 7:
            case 10:
            case 11:
            case 12: {
                u32 pat = oscType == 4 ? 1 : oscType == 11 ? 2 : oscType == 12 ? 3 : 0;
                u32 entry = pos >> 16;
                u32 packed = JASDsp::DSPRES_FILTER[128 + pat * 32 + (entry >> 1)];
                sample = (s16)(u16)((entry & 1) ? (packed & 0xFFFF) : (packed >> 16));
                pos = (pos + ((u32)pitch << 5)) % (64u << 16);
                break;
            }
            default:
                sample = ((pos >> 16) & 1) ? -16384 : 16384;
                pos += pitch;
                break;
            }
            accumL[i]   += (sample * volL)    >> 15;
            accumR[i]   += (sample * volR)    >> 15;
            fxSendL0[i] += (sample * volFxL0) >> 15;
            fxSendR0[i] += (sample * volFxR0) >> 15;
            fxSendL1[i] += (sample * volFxL1) >> 15;
            fxSendR1[i] += (sample * volFxR1) >> 15;
        }
        voice->samplePos = pos;
        return;
    }

    size_t waveBytes = 0;
    if (!pcDspGetWaveByteCount(&channelState, &waveBytes) ||
        !pcDspIsReadableRange(waveData, waveBytes)) {
        pcDspDeactivateVoice(channel, voice, false);
        return;
    }

    u16 bytesPerBlock = channelState.mBytesPerBlock;
    u16 samplesPerBlock = channelState.mSamplesPerBlock;
    u32 totalWaveSamples = channelState.mEndSample;
    u32 loopStart = channelState.mLoopStartSample;
    bool loopEnabled = channelState.field_0x102 != 0;
    u16 pitch = channelState.mPitch;

    if (totalWaveSamples == 0 || pitch == 0) return;

    if (bytesPerBlock != 9 && bytesPerBlock != 2 && bytesPerBlock != 1) {
        pcDspDeactivateVoice(channel, voice, false);
        return;
    }


    s32 volL = 0, volR = 0;
    s32 volFxL0 = 0, volFxR0 = 0;
    s32 volFxL1 = 0, volFxR1 = 0;

    if (channelState.mAutoMixerBeenSet) {
        u16 autoVol  = channelState.mAutoMixerVolume;
        u8 pan       = (channelState.mAutoMixerPanDolby >> 8) & 0xFF;
        u8 fxmix     = (channelState.mAutoMixerFxMix >> 8) & 0xFF;

        int fxBase = pcFxAutoBase();
        if (fxBase < 0) fxmix = 0;

        s32 fxVol  = fxmix ? (s32)autoVol * fxmix / 127 : 0;

        f32 gl, gr;
        pcPanGains(pan, &gl, &gr);
        volL    = (s32)(autoVol * gl);
        volR    = (s32)(autoVol * gr);
        if (fxBase == 2) {
            volFxL1 = (s32)(fxVol * gl);
            volFxR1 = (s32)(fxVol * gr);
        } else {
            volFxL0 = (s32)(fxVol * gl);
            volFxR0 = (s32)(fxVol * gr);
        }
    } else {
        for (int bus = 0; bus < DSP_OUTPUT_CHANNELS; bus++) {
            MixerEntry* mix = getMixerEntry((JASDsp::TChannel*)&channelState, bus);
            u16 conn = mix->busConnect;
            s32 vol = mix->targetVol;
            if (vol == 0) continue;

            if (conn == kBusConnectTable[1]) { volL += vol; continue; }
            if (conn == kBusConnectTable[2]) { volR += vol; continue; }

            if (conn == kBusConnectTable[3]) { volFxL0 += vol; continue; }
            if (conn == kBusConnectTable[4]) { volFxR0 += vol; continue; }
            if (conn == kBusConnectTable[5]) { volFxL1 += vol; continue; }
            if (conn == kBusConnectTable[6]) { volFxR1 += vol; continue; }

            if (conn == kBusConnectTable[7]) { volL += vol; continue; }
            if (conn == kBusConnectTable[8]) { volR += vol; continue; }

            volL += vol; volR += vol;
        }
    }

    const s32 lastL = voice->lastVolL, lastR = voice->lastVolR;
    const s32 lastL0 = voice->lastVolL0, lastR0 = voice->lastVolR0;
    const s32 lastL1 = voice->lastVolL1, lastR1 = voice->lastVolR1;
    const s64 total = (s64)totalSamples;

    const s32 rampStepL  = (s32)((((s64)(volL   - lastL))  << 16) / total);
    const s32 rampStepR  = (s32)((((s64)(volR   - lastR))  << 16) / total);
    const s32 rampStepL0 = (s32)((((s64)(volFxL0 - lastL0)) << 16) / total);
    const s32 rampStepR0 = (s32)((((s64)(volFxR0 - lastR0)) << 16) / total);
    const s32 rampStepL1 = (s32)((((s64)(volFxL1 - lastL1)) << 16) / total);
    const s32 rampStepR1 = (s32)((((s64)(volFxR1 - lastR1)) << 16) / total);

    s32 rampFixedL  = ((s32)lastL  << 16);
    s32 rampFixedR  = ((s32)lastR  << 16);
    s32 rampFixedL0 = ((s32)lastL0 << 16);
    s32 rampFixedR0 = ((s32)lastR0 << 16);
    s32 rampFixedL1 = ((s32)lastL1 << 16);
    s32 rampFixedR1 = ((s32)lastR1 << 16);

    s32 cachedBlock = -1;
    s16 cachedData[16];

    for (u32 i = 0; i < totalSamples; i++) {
        rampFixedL  += rampStepL;
        rampFixedR  += rampStepR;
        rampFixedL0 += rampStepL0;
        rampFixedR0 += rampStepR0;
        rampFixedL1 += rampStepL1;
        rampFixedR1 += rampStepR1;

        s32 curVolL  = rampFixedL  >> 16;
        s32 curVolR  = rampFixedR  >> 16;
        s32 curVolL0 = rampFixedL0 >> 16;
        s32 curVolR0 = rampFixedR0 >> 16;
        s32 curVolL1 = rampFixedL1 >> 16;
        s32 curVolR1 = rampFixedR1 >> 16;
        u32 sampleIdx = voice->samplePos >> 12;
        u32 frac = voice->samplePos & 0xFFF;

        if (sampleIdx >= totalWaveSamples) {
            if (loopEnabled && loopStart < totalWaveSamples) {
                voice->samplePos = (loopStart << 12) | frac;
                sampleIdx = loopStart;
                voice->yn1 = channelState.mpLast;
                voice->yn2 = channelState.mpPenult;
                voice->lastBlockIdx = (s32)(loopStart / 16) - 1;
            } else {
                pcDspDeactivateVoice(channel, voice, true);
                break;
            }
        }

        s32 sm1 = 0, sA = 0, sB = 0, sC = 0;
        const bool loopOk = loopEnabled && loopStart < totalWaveSamples;

        if (bytesPerBlock == 9 && samplesPerBlock == 16) {
            s32 blockIdx = sampleIdx / 16;
            s32 sampleInBlock = sampleIdx % 16;

            if (blockIdx != voice->lastBlockIdx) {
                if (!decodeBlocksUpTo(voice, waveData, blockIdx)) {
                    pcDspDeactivateVoice(channel, voice, false);
                    break;
                }
            }

            sA = voice->decodedBlock[sampleInBlock];
            sm1 = sampleInBlock > 0 ? voice->decodedBlock[sampleInBlock - 1] : voice->prevSample;

            bool fail = false;
            s32 fwd[2];
            for (int k = 1; k <= 2; k++) {
                u32 logical = sampleIdx + k;
                bool wrapped = false;
                if (logical >= totalWaveSamples) {
                    if (!loopOk) { fwd[k - 1] = sA; continue; }
                    logical = loopStart + (logical - totalWaveSamples);
                    wrapped = true;
                }
                s32 lb = logical / 16;
                if (lb == blockIdx) {
                    fwd[k - 1] = voice->decodedBlock[logical % 16];
                    continue;
                }
                if (lb == cachedBlock) {
                    fwd[k - 1] = cachedData[logical % 16];
                    continue;
                }
                const u8* blk = waveData + lb * 9;
                if (!pcDspIsReadableRange(blk, 9)) { fail = true; break; }
                s32 tmpYn1 = wrapped ? channelState.mpLast : voice->yn1;
                s32 tmpYn2 = wrapped ? channelState.mpPenult : voice->yn2;
                decodeADPCMBlockPC(blk, cachedData, &tmpYn1, &tmpYn2);
                cachedBlock = lb;
                fwd[k - 1] = cachedData[logical % 16];
            }
            if (fail) {
                pcDspDeactivateVoice(channel, voice, false);
                break;
            }
            sB = fwd[0];
            sC = fwd[1];
        } else {
            auto rawAt = [&](s64 idx, s32 fallback) -> s32 {
                if (idx < 0) idx = 0;
                if (idx >= (s64)totalWaveSamples) {
                    if (!loopOk) return fallback;
                    idx = (s64)loopStart + (idx - (s64)totalWaveSamples);
                    if (idx >= (s64)totalWaveSamples) return fallback;
                }
                if (bytesPerBlock == 2) {
                    const u8* ptr = waveData + idx * 2;
                    return (s16)((ptr[0] << 8) | ptr[1]);
                }
                return (s16)((waveData[idx] - 128) * 256);
            };
            sA = rawAt(sampleIdx, 0);
            sm1 = sampleIdx > 0 ? rawAt((s64)sampleIdx - 1, sA) : sA;
            sB = rawAt((s64)sampleIdx + 1, sA);
            sC = rawAt((s64)sampleIdx + 2, sB);
        }

        s32 sample;
        if (frac == 0 && (pitch & 0xFFF) == 0) {
            sample = sA;
        } else {
            s32 taps[4];
            pcResampleTaps(frac, taps);
            sample = clampS16((taps[0] * sm1 + taps[1] * sA + taps[2] * sB + taps[3] * sC) >> 15);
        }

        sample = applyFIR(channelState.fir_filter_params, voice->firHistory, voice->firPos, sample);
        sample = applyIIR(channelState.iir_filter_params, voice->iirState, sample);

        accumL[i]   += ((s32)sample * curVolL)   >> 15;
        accumR[i]   += ((s32)sample * curVolR)   >> 15;
        fxSendL0[i] += ((s32)sample * curVolL0) >> 15;
        fxSendR0[i] += ((s32)sample * curVolR0) >> 15;
        fxSendL1[i] += ((s32)sample * curVolL1) >> 15;
        fxSendR1[i] += ((s32)sample * curVolR1) >> 15;

        voice->samplePos += pitch;
    }

    voice->lastVolL = volL; voice->lastVolR = volR; voice->lastVolL0 = volFxL0; voice->lastVolR0 = volFxR0;
    voice->lastVolL1 = volFxL1; voice->lastVolR1 = volFxR1;
    channel->field_0x10c = voice->samplePos >> 12;
}

static int pcFxDestination(u16 addr) {
    switch (addr & ~0xF) {
    case 0x0D00: return 4;
    case 0x0D60: return 5;
    case 0x0DC0: return 0;
    case 0x0E20: return 1;
    case 0x0E80: return 2;
    case 0x0EE0: return 3;
    default: return -1;
    }
}

static void processFXLine(JASDsp::FxBuf* fx, int line, s32* const* bufs, u32 totalSamples, PCFxState* state) {
    s32* fxSend = bufs[line];
    if (!fx->field_0x0) return;
    s16* delayBuf = fx->field_0x4;
    if (!delayBuf) return;

    u32 delaySamples = (u32)fx->field_0x2 * 80;
    if (delaySamples < 8) return;
    if (!pcDspIsReadableRange(delayBuf, delaySamples * sizeof(s16))) return;

    int dest1 = pcFxDestination(fx->field_0x8);
    int dest2 = pcFxDestination(fx->field_0xc);
    if (dest1 >= 0 && dest1 < 4 && dest1 <= line) dest1 = -1;
    if (dest2 >= 0 && dest2 < 4 && dest2 <= line) dest2 = -1;
    s32 gain1 = (s32)(s16)fx->field_0xa;
    s32 gain2 = (s32)(s16)fx->field_0xe;

    f32 gain = g_baseMixerLevel / 8.0f;
    f32 invGain = (gain > 0.0f) ? (1.0f / gain) : 0.0f;

    s32 wp = state->writePos;
    if (wp < 0 || wp >= (s32)delaySamples) {
        wp = 0;
    }

    for (u32 i = 0; i < totalSamples; i++) {
        s32 filtered = 0;
        const u16* coef = fx->field_0x10;
        u32 rp = (u32)wp;
        for (int k = 0; k < 8; k++) {
            filtered += (s32)(s16)coef[k] * (s32)delayBuf[rp];
            rp = (rp + 1 >= delaySamples) ? 0 : (rp + 1);
        }
        filtered >>= 15;

        delayBuf[wp] = (s16)clampS16((s32)(fxSend[i] * gain));

        s32 out = (s32)(filtered * invGain);
        if (dest1 >= 0 && gain1) bufs[dest1][i] += (s32)(((s64)out * gain1) >> 15);
        if (dest2 >= 0 && gain2) bufs[dest2][i] += (s32)(((s64)out * gain2) >> 15);

        wp = (wp + 1 >= (s32)delaySamples) ? 0 : (wp + 1);
    }

    state->writePos = wp;
}

// Need to access JASDriver to reset DSP status
#include "JSystem/JAudio2/JASAiCtrl.h"

void DsyncFrame2ch(u32 numSubframes, uintptr_t leftBufAddr, uintptr_t rightBufAddr) {
    if (!JASDsp::CH_BUF) return;

    memcpy(g_channelSnapshot, JASDsp::CH_BUF, sizeof(g_channelSnapshot));
    g_hasFxSnapshot = JASDsp::FX_BUF != NULL;
    if (g_hasFxSnapshot) {
        memcpy(g_fxBufSnapshot, JASDsp::FX_BUF, sizeof(g_fxBufSnapshot));
    }

    s16* leftBuf = (s16*)leftBufAddr;
    s16* rightBuf = (s16*)rightBufAddr;
    u32 totalSamples = numSubframes * 80;
    if (totalSamples == 0 || totalSamples > PC_DSP_MAX_SAMPLES) {
        return;
    }

    s32 accumL[PC_DSP_MAX_SAMPLES];
    s32 accumR[PC_DSP_MAX_SAMPLES];
    s32 fxSendL0[PC_DSP_MAX_SAMPLES];
    s32 fxSendR0[PC_DSP_MAX_SAMPLES];
    s32 fxSendL1[PC_DSP_MAX_SAMPLES];
    s32 fxSendR1[PC_DSP_MAX_SAMPLES];

    memset(accumL,   0, totalSamples * sizeof(s32));
    memset(accumR,   0, totalSamples * sizeof(s32));
    memset(fxSendL0, 0, totalSamples * sizeof(s32));
    memset(fxSendR0, 0, totalSamples * sizeof(s32));
    memset(fxSendL1, 0, totalSamples * sizeof(s32));
    memset(fxSendR1, 0, totalSamples * sizeof(s32));

    {
        s32 maxVol = 0, fxCount = 0, oscCount = 0;
        for (int ch = 0; ch < JASDsp::DSP_CHANNEL_COUNT; ch++) {
            const JASDsp::TChannel* channel = &g_channelSnapshot[ch];
            if (!channel->mIsActive) continue;

            if (channel->mWaveAramAddress == 0 && channel->mPitch != 0)
                oscCount++;

            for (int bus = 2; bus <= 3; bus++) {
                MixerEntry* mix = getMixerEntry((JASDsp::TChannel*)channel, bus);
                s32 v = mix->targetVol < 0 ? -mix->targetVol : mix->targetVol;
                if (v > 0) { fxCount++; if (v > maxVol) maxVol = v; }
            }
        }
        g_voiceFxMaxVol = maxVol;
        g_voiceFxCount  = fxCount;
        g_oscVoiceCount = oscCount;
    }

    for (int ch = 0; ch < JASDsp::DSP_CHANNEL_COUNT; ch++) {
        JASDsp::TChannel* channel = &JASDsp::CH_BUF[ch];
        const JASDsp::TChannel* channelState = &g_channelSnapshot[ch];
        PCDspVoice* voice = &g_dspVoices[ch];
        mixChannelADPCM(channel, channelState, voice,
                        accumL, accumR,
                        fxSendL0, fxSendR0,
                        fxSendL1, fxSendR1,
                        totalSamples);
    }

    {
        s32 pk[4] = {0, 0, 0, 0};
        for (u32 i = 0; i < totalSamples; i++) {
            s32 v;
            v = fxSendL0[i]; if (v < 0) v = -v; if (v > pk[0]) pk[0] = v;
            v = fxSendR0[i]; if (v < 0) v = -v; if (v > pk[1]) pk[1] = v;
            v = fxSendL1[i]; if (v < 0) v = -v; if (v > pk[2]) pk[2] = v;
            v = fxSendR1[i]; if (v < 0) v = -v; if (v > pk[3]) pk[3] = v;
        }
        for (int i = 0; i < 4; i++) g_fxSendPeak[i] = pk[i];
    }

    if (g_reverbEnabled && g_hasFxSnapshot) {
        s32* fxBufs[6] = {fxSendL0, fxSendR0, fxSendL1, fxSendR1, accumL, accumR};
        for (int line = 0; line < 4; line++) {
            processFXLine(&g_fxBufSnapshot[line], line, fxBufs, totalSamples, &g_fxState[line]);
        }
    }

    f32 gain = g_baseMixerLevel / 8.0f;
    bool mirror = pcMirrorModeIsActive();


    for (u32 i = 0; i < totalSamples; i++) {
        s16 l = clampS16((s32)(accumL[i] * gain));
        s16 r = clampS16((s32)(accumR[i] * gain));
        leftBuf[i]  = mirror ? r : l;
        rightBuf[i] = mirror ? l : r;
    }


    // On PC, DSP processing is synchronous (not async like real hardware).
    // Reset sDspStatus to 0 so the next frame can be processed.
    JASDriver::sDspStatus = 0;
}

void DsyncFrame4ch(u32 param_0, uintptr_t param_1, uintptr_t param_2, uintptr_t param_3, uintptr_t param_4) {
    DsyncFrame2ch(param_0, param_1, param_2);
    (void)param_3;
    (void)param_4;
}

void DsyncFrame2(u32 param_0, uintptr_t param_1, uintptr_t param_2) {
    DsyncFrame2ch(param_0, param_1, param_2);
}
