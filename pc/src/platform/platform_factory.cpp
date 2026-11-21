#include "cr/platform/platform_factory.hpp"

#if defined(__SWITCH__)
#include "cr/platform/impl/platform_switch.hpp"
#elif PLATFORM_ANDROID
#include "cr/platform/impl/platform_android.hpp"
#elif PLATFORM_IOS
#include "cr/platform/impl/platform_ios.hpp"
#elif defined(CR_PLATFORM_WINDOWS)
#include "cr/platform/impl/platform_windows.hpp"
#elif defined(CR_PLATFORM_APPLE)
#include "cr/platform/impl/platform_apple.hpp"
#elif defined(CR_PLATFORM_LINUX)
#include "cr/platform/impl/platform_linux.hpp"
#elif defined(CR_PLATFORM_POSIX)
#include "cr/platform/impl/platform_posix.hpp"
#endif

namespace cr::platform {
    std::unique_ptr<cr::platform::IPlatform> CreatePlatform() {
#if defined(__SWITCH__)
        return std::make_unique<cr::platform::impl::PlatformSwitch>();
#elif PLATFORM_ANDROID
        return std::make_unique<cr::platform::impl::PlatformAndroid>();
#elif PLATFORM_IOS
        return std::make_unique<cr::platform::impl::PlatformIOS>();
#elif defined(CR_PLATFORM_WINDOWS)
        return std::make_unique<cr::platform::impl::PlatformWindows>();
#elif defined(CR_PLATFORM_APPLE)
        return std::make_unique<cr::platform::impl::PlatformApple>();
#elif defined(CR_PLATFORM_LINUX)
        return std::make_unique<cr::platform::impl::PlatformLinux>();
#elif defined(CR_PLATFORM_POSIX)
        return std::make_unique<cr::platform::impl::PlatformPosix>();
#else
#error "[src/platform/platform_factory.cpp] No platform implementation selected"
#endif
    }
}
