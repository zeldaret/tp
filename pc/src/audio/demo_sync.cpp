#include "cr/audio/demo_sync.hpp"

#include "cr/core/frames/frame_pacer.hpp"
#include "cr/core/game_version.hpp"

#include "d/d_demo.h"
#include "rainfall/audio/audio.h"
#include "rainfall/input/hooks.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace cr::audio {
    namespace {
        struct Keyframe {
            uint32_t demoFrame;
            double streamSeconds;
        };

        struct DemoSync {
            const char *streamFile;
            std::span<const Keyframe> keyframes;
        };

        constexpr Keyframe toalVillageKeyframes[] = {
            {1571, 0.0},
            {1645, 2.81},
            {2970, 51.42},
            {3638, 75.51},
            {4680, 113.46},
        };

        constexpr DemoSync demoSyncs[] = {
            {"ToalVillage_d03.ast", toalVillageKeyframes},
        };

        constexpr double holdToleranceSeconds = 0.2;
        constexpr double catchUpSeconds = 2.0;
        constexpr double clockSmoothingSeconds = 0.5;
        constexpr double resyncSeconds = 0.25;
        constexpr double minTickScale = 0.5;
        constexpr int stallTicks = 30;

        struct Playback {
            const DemoSync *sync;
            uint32_t demoFrame;
            uint32_t token;
            uint64_t playedSamples;
            double streamSeconds;
        };

        struct StallWatch {
            uint32_t token = 0;
            uint64_t playedSamples = 0;
            int unchangedTicks = 0;
        };

        StallWatch stallWatch;

        struct StreamClock {
            uint32_t token = 0;
            double seconds = 0.0;
            uint64_t lastNs = 0;
        };

        StreamClock streamClock;

        uint64_t steadyNs() {
            return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
        }

        double smoothedStreamSeconds(uint32_t token, double rawSeconds) {
            const uint64_t nowNs = steadyNs();
            if (token != streamClock.token || streamClock.lastNs == 0) {
                streamClock = {token, rawSeconds, nowNs};
                return rawSeconds;
            }
            const double elapsedSeconds = static_cast<double>(nowNs - streamClock.lastNs) / 1.0e9;
            streamClock.lastNs = nowNs;
            const double predicted = streamClock.seconds + elapsedSeconds;
            const double error = rawSeconds - predicted;
            if (std::abs(error) > resyncSeconds) {
                streamClock.seconds = rawSeconds;
            } else {
                streamClock.seconds = predicted + error * std::min(1.0, elapsedSeconds / clockSmoothingSeconds);
            }
            return streamClock.seconds;
        }

        const char *baseName(const char *path) {
            const char *base = path;
            for (const char *cursor = path; *cursor != '\0'; cursor++) {
                if (*cursor == '/' || *cursor == '\\') {
                    base = cursor + 1;
                }
            }
            return base;
        }

        bool sameFileName(const char *path, const char *fileName) {
            const char *base = baseName(path);
            while (*base != '\0' && *fileName != '\0') {
                if (std::tolower(static_cast<unsigned char>(*base)) != std::tolower(
                        static_cast<unsigned char>(*fileName))) {
                    return false;
                }
                base++;
                fileName++;
            }
            return *base == '\0' && *fileName == '\0';
        }

        const DemoSync *findSync(const char *path) {
            for (const DemoSync &sync: demoSyncs) {
                if (sameFileName(path, sync.streamFile)) {
                    return &sync;
                }
            }
            return nullptr;
        }

        std::size_t segmentIndex(std::span<const Keyframe> keyframes, double demoFrame) {
            std::size_t index = 0;
            while (index + 2 < keyframes.size() && demoFrame >= keyframes[index + 1].demoFrame) {
                index++;
            }
            return index;
        }

        double secondsPerFrameAt(std::span<const Keyframe> keyframes, double demoFrame) {
            const std::size_t index = segmentIndex(keyframes, demoFrame);
            const Keyframe &from = keyframes[index];
            const Keyframe &to = keyframes[index + 1];
            return (to.streamSeconds - from.streamSeconds) / static_cast<double>(to.demoFrame - from.demoFrame);
        }

        double streamSecondsAt(std::span<const Keyframe> keyframes, double demoFrame) {
            const Keyframe &from = keyframes[segmentIndex(keyframes, demoFrame)];
            return from.streamSeconds + (demoFrame - from.demoFrame) * secondsPerFrameAt(keyframes, demoFrame);
        }

        bool readPlayback(Playback &rPlayback) {
            if (cr::game::IsWii()) {
                return false;
            }

            rainfall::InputSnapshot input;
            rainfall::input::hooksGetSnapshot(&input);
            if (input.turbo || dDemo_c::getMode() != 1) {
                return false;
            }

            PCASTPosition position;
            if (!PC_GetASTPosition(&position) || position.sampleRate == 0) {
                return false;
            }

            const DemoSync *sync = findSync(position.path);
            if (sync == nullptr || sync->keyframes.size() < 2) {
                return false;
            }

            const uint32_t demoFrame = dDemo_c::getFrameNoMsg();
            if (demoFrame < sync->keyframes.front().demoFrame || demoFrame >= sync->keyframes.back().demoFrame) {
                return false;
            }

            rPlayback.sync = sync;
            rPlayback.demoFrame = demoFrame;
            rPlayback.token = position.token;
            rPlayback.playedSamples = position.playedSamples;
            const double rawSeconds = static_cast<double>(position.playedSamples) / static_cast<double>(position.
                                          sampleRate);
            rPlayback.streamSeconds = smoothedStreamSeconds(position.token, rawSeconds);
            return true;
        }

        bool updateStall(const Playback &playback) {
            if (playback.token != stallWatch.token || playback.playedSamples != stallWatch.playedSamples) {
                stallWatch = {playback.token, playback.playedSamples, 0};
                return false;
            }

            stallWatch.unchangedTicks++;
            return stallWatch.unchangedTicks > stallTicks;
        }
    }

    bool shouldHoldDemoFrame() {
        Playback playback;
        if (!readPlayback(playback)) {
            stallWatch = {};
            streamClock = {};
            return false;
        }

        if (updateStall(playback)) {
            return false;
        }

        const double nextFrameSeconds = streamSecondsAt(playback.sync->keyframes, playback.demoFrame + 1.0);
        return nextFrameSeconds > playback.streamSeconds + holdToleranceSeconds;
    }

    float demoTickScale() {
        Playback playback;
        if (!readPlayback(playback) || stallWatch.unchangedTicks > stallTicks) {
            return 1.0f;
        }

        const std::span<const Keyframe> keyframes = playback.sync->keyframes;
        const double secondsPerFrame = secondsPerFrameAt(keyframes, playback.demoFrame);
        if (secondsPerFrame <= 0.0) {
            return 1.0f;
        }

        const double simFps = 1.0e9 / static_cast<double>(core::SIM_FRAME_NS);
        const double demoFps = 1.0 / secondsPerFrame;
        const double aheadSeconds = streamSecondsAt(keyframes, playback.demoFrame) - playback.streamSeconds;
        const double scale = demoFps / simFps * (1.0 - aheadSeconds / catchUpSeconds);
        return static_cast<float>(std::clamp(scale, minTickScale, 1.0));
    }
}
