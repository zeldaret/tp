
#if PLATFORM_PC
#include <Z2AudioCS/Z2AudioCS.h>
#include <Z2AudioCS/SpkSystem.h>
#include <JSystem/JAWExtSystem/JAWExtSystem.h>
#include <JSystem/JAudio2/JAUSectionHeap.h>
#include <JSystem/JAudio2/JASAudioThread.h>
#include <JSystem/JAudio2/JAISeMgr.h>
#include <JSystem/JAudio2/JAISeqMgr.h>
#include <JSystem/JAudio2/JAISoundInfo.h>
#include <JSystem/JAudio2/JAISoundStarter.h>
#include <JSystem/JAudio2/JAIStreamMgr.h>
#include <JSystem/JAudio2/JAUSoundInfo.h>
#include <Z2AudioLib/Z2Audience.h>
#include <Z2AudioLib/Z2EnvSeMgr.h>
#include <Z2AudioLib/Z2FxLineMgr.h>
#include <Z2AudioLib/Z2SceneMgr.h>
#include <Z2AudioLib/Z2SeMgr.h>
#include <Z2AudioLib/Z2SeqMgr.h>
#include <Z2AudioLib/Z2SoundInfo.h>
#include <Z2AudioLib/Z2SoundMgr.h>
#include <Z2AudioLib/Z2SoundObjMgr.h>
#include <Z2AudioLib/Z2SoundStarter.h>
#include <Z2AudioLib/Z2SpeechMgr2.h>
#include <Z2AudioLib/Z2StatusMgr.h>
#include <Z2AudioLib/Z2WolfHowlMgr.h>

template<> JAISeMgr* JASGlobalInstance<JAISeMgr>::sInstance{};
template<> JAISeqMgr* JASGlobalInstance<JAISeqMgr>::sInstance{};
template<> JAISoundInfo* JASGlobalInstance<JAISoundInfo>::sInstance{};
template<> JAISoundStarter* JASGlobalInstance<JAISoundStarter>::sInstance{};
template<> JAIStreamMgr* JASGlobalInstance<JAIStreamMgr>::sInstance{};
template<> JASAudioThread* JASGlobalInstance<JASAudioThread>::sInstance{};
template<> JASDefaultBankTable* JASGlobalInstance<JASDefaultBankTable>::sInstance{};
template<> JAUSectionHeap* JASGlobalInstance<JAUSectionHeap>::sInstance{};
template<> JAUSoundInfo* JASGlobalInstance<JAUSoundInfo>::sInstance{};
template<> JAUSoundNameTable* JASGlobalInstance<JAUSoundNameTable>::sInstance{};
template<> JAUSoundTable* JASGlobalInstance<JAUSoundTable>::sInstance{};
template<> Z2Audience* JASGlobalInstance<Z2Audience>::sInstance{};
template<> Z2EnvSeMgr* JASGlobalInstance<Z2EnvSeMgr>::sInstance{};
template<> Z2FxLineMgr* JASGlobalInstance<Z2FxLineMgr>::sInstance{};
template<> Z2SceneMgr* JASGlobalInstance<Z2SceneMgr>::sInstance{};
template<> Z2SeMgr* JASGlobalInstance<Z2SeMgr>::sInstance{};
template<> Z2SeqMgr* JASGlobalInstance<Z2SeqMgr>::sInstance{};
template<> Z2SoundInfo* JASGlobalInstance<Z2SoundInfo>::sInstance{};
template<> Z2SoundMgr* JASGlobalInstance<Z2SoundMgr>::sInstance{};
template<> Z2SoundObjMgr* JASGlobalInstance<Z2SoundObjMgr>::sInstance{};
template<> Z2SoundStarter* JASGlobalInstance<Z2SoundStarter>::sInstance{};
template<> Z2SpeechMgr2* JASGlobalInstance<Z2SpeechMgr2>::sInstance{};
template<> Z2StatusMgr* JASGlobalInstance<Z2StatusMgr>::sInstance{};
template<> Z2WolfHowlMgr* JASGlobalInstance<Z2WolfHowlMgr>::sInstance{};
template<> JHIComPortManager<JHICmnMem>* JHIComPortManager<JHICmnMem>::instance{};
#endif
