#include "cr/audio/volume.hpp"

#include "cr/core/config/config.hpp"

#include "Z2AudioLib/Z2AudioMgr.h"

#include <dolphin/os.h>

#include <algorithm>

extern "C" void PC_SetReverbEnabled(bool enabled);

namespace cr::audio {

namespace {

    float percentToScale(int percent) {
        return std::clamp(percent, 0, 100) / 100.0f;
    }

}  // namespace

float musicVolumeScale() {
    return percentToScale(Config::audio.music_vol.value);
}

float sfxVolumeScale() {
    return percentToScale(Config::audio.sfx_vol.value);
}

void applyChannels() {
    const u32 soundMode = Config::audio.channels.value == 0 ? OS_SOUND_MODE_STEREO : OS_SOUND_MODE_MONO;
    OSSetSoundMode(soundMode);
    if (Z2AudioMgr* pAudioMgr = Z2GetAudioMgr()) {
        pAudioMgr->setOutputMode(soundMode);
    }
}

void applyReverb() {
    PC_SetReverbEnabled(Config::audio.reverb_enabled.value);
}

void applyConfig() {
    Z2AudioMgr* pAudioMgr = Z2GetAudioMgr();
    if (pAudioMgr == nullptr) {
        return;
    }

    Z2SoundMgr& rSoundMgr = pAudioMgr->mSoundMgr;
    rSoundMgr.getSeqMgr()->getParams()->moveVolume(musicVolumeScale(), 0);
    rSoundMgr.getStreamMgr()->getParams()->moveVolume(musicVolumeScale(), 0);
    rSoundMgr.getSeMgr()->getParams()->moveVolume(sfxVolumeScale(), 0);
}

}  // namespace cr::audio
