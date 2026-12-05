#include "cr/core/frames/frame_pacer.hpp"

#include "cr/platform/iplatform.hpp"

#include "rainfall/dev/overlay.h"

namespace cr::core {

namespace {
    uint64_t frameDurationNs(int fpsLimit) {
        if (fpsLimit <= 0 || fpsLimit == 30) {
            return SIM_FRAME_NS;
        }

        return 1000000000ULL / static_cast<uint64_t>(fpsLimit);
    }

}  // namespace

FramePacer::FramePacer(platform::IPlatform& rPlatform, int fpsLimit)
    : mPlatform(rPlatform),
      mFrameNs(frameDurationNs(fpsLimit)),
      mUnlimited(fpsLimit <= 0),
      mLimit(fpsLimit),
      mNextFrameNs(rPlatform.GetTickNS()) {
}

uint64_t FramePacer::beginFrame() const {
    return mPlatform.GetTickNS();
}

void FramePacer::setLimit(int fpsLimit) {
    if (fpsLimit == mLimit) {
        return;
    }

    mLimit = fpsLimit;
    mFrameNs = frameDurationNs(fpsLimit);
    mUnlimited = fpsLimit <= 0;
    mNextFrameNs = mPlatform.GetTickNS();
}

void FramePacer::setSpeed(float speed) {
    mSpeed = speed;
}

void FramePacer::setFrameNs(uint64_t frameNs) {
    const bool unlimited = frameNs == 0;
    if (unlimited == mUnlimited && (unlimited || frameNs == mFrameNs)) {
        return;
    }

    mLimit = -1;
    mUnlimited = unlimited;
    mFrameNs = frameNs;
    mNextFrameNs = mPlatform.GetTickNS();
}

void FramePacer::endFrame(uint64_t frameStart) {
    const uint64_t now = mPlatform.GetTickNS();
    rainfall::dev::overlayPushFrameSample(static_cast<float>(now - frameStart) / 1.0e6f);

    if (mUnlimited) {
        return;
    }

    mNextFrameNs += static_cast<uint64_t>(static_cast<double>(mFrameNs) / mSpeed);

    if (now < mNextFrameNs) {
        mPlatform.DelayNS(mNextFrameNs - now);
    } else if (now - mNextFrameNs > 4 * mFrameNs) {
        mNextFrameNs = now;
    }
}

}  // namespace cr::core
