#include "cr/core/input/setup.hpp"

#include "cr/input/dpad.hpp"
#include "cr/input/gyro.hpp"
#include "rainfall/input/backend/input_backend.h"
#include "rainfall/input/gamepad.h"
#include "rainfall/input/local_source.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/frames/vdt.hpp"

#if PC_MOD
#include "cr/mod/api/microphone.hpp"
#endif

#if PLATFORM_ANDROID
#include "cr/input/touch/touch_overlay_android.hpp"
#endif

#include <algorithm>
#include <array>

namespace {
    bool isIdle(const rainfall::pad::Status &status) {
        return status.button == 0 && status.triggerL == 0 && status.triggerR == 0 && status.analogA == 0 &&
               status.analogB == 0;
    }

    unsigned sMaskedButtons = 0;

    class GatedSource final : public rainfall::pad::ISource {
    public:
        void attach(ISource *inner) { mInner = inner; }

        void block() {
            mState = State::Blocked;
            if (mInner != nullptr) {
                mInner->SetMotor(PAD_MOTOR_STOP_HARD);
            }
        }

        void unblock() {
            if (mState == State::Blocked) {
                mState = State::AwaitRelease;
            }
        }

        bool IsConnected() override { return mInner != nullptr && mInner->IsConnected(); }

        void Read(rainfall::pad::Status *out) override {
            if (mState == State::Blocked) {
                *out = {};
                return;
            }
            mInner->Read(out);
            if (mState == State::AwaitRelease) {
                if (!isIdle(*out)) {
                    *out = {};
                    return;
                }
                mState = State::Open;
            }
            out->button &= ~sMaskedButtons;
        }

        void ReadUngated(rainfall::pad::Status *out) {
            if (mInner != nullptr) {
                mInner->Read(out);
            }
        }

        void Reset() override { mInner->Reset(); }
        void SetMotor(u32 command) override { mInner->SetMotor(mState == State::Blocked ? PAD_MOTOR_STOP : command); }
        void Tick() override { mInner->Tick(); }

    private:
        enum class State {
            Open,
            Blocked,
            AwaitRelease,
        };

        ISource *mInner = nullptr;
        State mState = State::Open;
    };

    std::array<GatedSource, PAD_MAX_CONTROLLERS> sGates;
    int sGateCount = 0;
    unsigned sBlockers = 0;

    void gateSources() {
        const int channels = std::min<int>(rainfall::pad::GetMaxChannels(), PAD_MAX_CONTROLLERS);
        for (int ch = 0; ch < channels; ch++) {
            rainfall::pad::ISource *inner = rainfall::pad::internal::getSource(ch);
            if (inner == nullptr) {
                continue;
            }
            sGates[ch].attach(inner);
            rainfall::pad::registerSource(ch, &sGates[ch]);
            sGateCount = ch + 1;
        }
    }

    void scaleMouseToTickRate() {
        const float delta = cr::vdt::get();
        if (delta <= 0.0f) {
            return;
        }
        for (int ch = 0; ch < rainfall::input::kMaxGamepads; ch++) {
            if (rainfall::pad::LocalSource *src = rainfall::pad::getLocalSource(ch)) {
                src->SetMouseSensitivity(Config::input.mouse_sensitivity / delta);
            }
        }
    }
}

void cr::input::ProcessEvent(void* event) {
    cr::input::gyro::processEvent(event);
    rainfall::input::processEvent(event);
#if PC_MOD
    mod::api::MicrophoneManager::instance().handleEvent(static_cast<const SDL_Event*>(event));
#endif
}

void cr::input::Initialize() {
#if PLATFORM_ANDROID
    cr::input::touch::android::Install();
#endif
    rainfall::input::gamepadInitAttached();
    rainfall::pad::initLocalSources();
    gateSources();
    rainfall::pad::updateGamepadAssignments();

    Config::input.registerWithRainfall();
}

void cr::input::Tick() {
    scaleMouseToTickRate();
#if PLATFORM_ANDROID
    cr::input::touch::android::Update();
#endif
    rainfall::pad::tickAll();
    rainfall::pad::updateGamepadAssignments();
    cr::input::dpad::update();
    cr::input::gyro::tick();
}

void cr::input::SetGameInputBlocked(InputBlocker blocker, bool blocked) {
    const unsigned bit = static_cast<unsigned>(blocker);
    const bool wasBlocked = sBlockers != 0;
    sBlockers = blocked ? (sBlockers | bit) : (sBlockers & ~bit);
    if (wasBlocked == (sBlockers != 0)) {
        return;
    }
    for (int ch = 0; ch < sGateCount; ch++) {
        if (sBlockers != 0) {
            sGates[ch].block();
        } else {
            sGates[ch].unblock();
        }
    }
}

void cr::input::SetMaskedButtons(unsigned buttons) {
    sMaskedButtons = buttons;
}

bool cr::input::IsGameInputBlockedBy(InputBlocker blocker) {
    return (sBlockers & static_cast<unsigned>(blocker)) != 0;
}

bool cr::input::ReadRawPad(int channel, rainfall::pad::Status* out) {
    if (channel < 0 || channel >= sGateCount) {
        return false;
    }
    sGates[channel].ReadUngated(out);
    return true;
}

bool cr::input::PollBindingCapture(bool keyboard, bool gamepad, rainfall::input::Binding &captured) {
    if (keyboard) {
        int key = 0;
        if (rainfall::input::pollLastPressedKey(&key) && InputConfig::isListenCandidate(key)) {
            captured = {rainfall::input::SourceType::Keyboard, key};
            return true;
        }
    }
    if (gamepad) {
        int device = -1;
        if (rainfall::input::pollLastGamepadInput(&device, &captured)) {
            return true;
        }
    }
    return false;
}
