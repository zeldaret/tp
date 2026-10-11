#pragma once

#include <cstdint>

namespace cr::platform {
class IPlatform;
}

namespace cr::core {

constexpr uint64_t SIM_FRAME_NS = 1001000000000ULL / 30000;

class FramePacer {
public:
    FramePacer(platform::IPlatform& rPlatform, int fpsLimit);

    uint64_t beginFrame() const;
    void endFrame(uint64_t frameStart);
    void setLimit(int fpsLimit);
    void setSpeed(float speed);
    void setFrameNs(uint64_t frameNs);

private:
    platform::IPlatform& mPlatform;
    uint64_t mFrameNs;
    bool mUnlimited;
    int mLimit;
    float mSpeed = 1.0f;
    uint64_t mNextFrameNs;
};

}  // namespace cr::core
