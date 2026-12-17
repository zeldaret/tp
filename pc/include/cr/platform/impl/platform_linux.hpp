#pragma once

#include "cr/platform/impl/platform_posix.hpp"

#include <cstdio>
#include <string>

namespace cr::platform::impl {
    class PlatformLinux : public PlatformPosix {
    public:
        virtual ~PlatformLinux() = default;

        std::string GetName() const override;
        void OnWindowCreated() override;

    protected:
        void WriteRegisters(FILE* log, void* ctx) override;
        void WriteBacktrace(FILE* log) override;
        void WriteMemoryInfo(FILE* log) override;
    };
}
