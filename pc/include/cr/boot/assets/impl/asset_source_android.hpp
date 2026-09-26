#pragma once

#include "cr/boot/assets/iasset_source.hpp"
#include "cr/platform/iplatform.hpp"

#include <string>

namespace cr::boot::assets::impl {
    class AssetSourceAndroid : public cr::boot::assets::IAssetSource {
    public:
        explicit AssetSourceAndroid(cr::platform::IPlatform& platform);
        ~AssetSourceAndroid() override = default;

        bool EnsureDataDirectory() override;
        bool AcquireDiscImage(std::string& outPath) override;

    private:
        cr::platform::IPlatform& mPlatform;
    };
}
