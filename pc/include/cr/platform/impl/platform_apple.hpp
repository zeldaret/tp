#pragma once

#include "cr/platform/impl/platform_posix.hpp"

#include <cstddef>
#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformApple : public PlatformPosix {
    public:
        virtual ~PlatformApple() = default;

        std::string GetName() const override;

        const char* GetDefaultGpuDriver() const override;
        size_t GetMemoryFootprint() const override;

    protected:
        void WriteRegisters(FILE* log, void* ctx) override;
        void WriteBacktrace(FILE* log) override;
        void WriteMemoryInfo(FILE* log) override;
    };
}
