#include "cr/mod/running_mod.hpp"

#include "cr/mod/context.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstring>

namespace cr::mod::running {
    namespace {
        constexpr int kMaxNamedLevels = 32;
        constexpr std::size_t kMaxIdBytes = 128;

        char sIds[kMaxNamedLevels][kMaxIdBytes];
        std::atomic<int> sLevels{0};
        std::atomic<bool> sStarting{false};
    }

    void enter(std::string_view modId) {
        if (!onMainThread())
            return;

        const int level = sLevels.load();
        if (level < kMaxNamedLevels) {
            const std::size_t length = std::min(modId.size(), kMaxIdBytes - 1);
            std::memcpy(sIds[level], modId.data(), length);
            sIds[level][length] = '\0';
        }
        sLevels.store(level + 1);
    }

    void leave() {
        if (onMainThread())
            sLevels.fetch_sub(1);
    }

    RunningMod current() {
        if (!onMainThread())
            return {};

        for (int level = std::min(sLevels.load(), kMaxNamedLevels) - 1; level >= 0; --level) {
            if (sIds[level][0])
                return {sIds[level], sStarting.load()};
        }
        return {};
    }

    StartScope::StartScope() : outerStarting_(sStarting.exchange(true)) {}

    StartScope::~StartScope() {
        sStarting.store(outerStarting_);
    }
}
