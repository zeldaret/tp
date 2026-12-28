#pragma once

#include "cr/platform/impl/platform_posix.hpp"

#include <string>

namespace cr::platform::impl {
    class PlatformLinux : public PlatformPosix {
    public:
        virtual ~PlatformLinux() = default;

        std::string GetName() const override;
        void OnWindowCreated() override;

    protected:
        void InstallCrashHandler() override;
    };
}
