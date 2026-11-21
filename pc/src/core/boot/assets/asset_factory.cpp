#include "cr/boot/assets/asset_factory.hpp"

#if defined(__SWITCH__)
#include "cr/boot/assets/impl/asset_source_switch.hpp"
#elif PLATFORM_ANDROID
#include "cr/boot/assets/impl/asset_source_android.hpp"
#elif PLATFORM_IOS
#include "cr/boot/assets/impl/asset_source_ios.hpp"
#elif defined(CR_PLATFORM_WINDOWS) || defined(CR_PLATFORM_POSIX)
#include "cr/boot/assets/impl/asset_source_desktop.hpp"
#endif

namespace cr::boot::assets {
    std::unique_ptr<IAssetSource> CreateAssetSource(cr::platform::IPlatform& platform) {
#if defined(__SWITCH__)
        return std::make_unique<impl::AssetSourceSwitch>(platform);
#elif PLATFORM_ANDROID
        return std::make_unique<impl::AssetSourceAndroid>(platform);
#elif PLATFORM_IOS
        return std::make_unique<impl::AssetSourceIOS>(platform);
#elif defined(CR_PLATFORM_WINDOWS) || defined(CR_PLATFORM_POSIX)
        return std::make_unique<impl::AssetSourceDesktop>(platform);
#else // Later we can use this to add support for other platforms, like consoles or mobile that dont use the typical desktop asset source
#error "[src/core/boot/assets/asset_factory.cpp] No asset source implementation selected"
#endif
    }
}
