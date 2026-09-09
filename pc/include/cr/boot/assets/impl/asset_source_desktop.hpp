#pragma once

#include "cr/boot/assets/iasset_source.hpp"
#include "cr/platform/iplatform.hpp"

#include <string>

namespace cr::boot::assets::impl {
    class AssetSourceDesktop : public cr::boot::assets::IAssetSource {
    public:
        explicit AssetSourceDesktop(cr::platform::IPlatform& platform);
        virtual ~AssetSourceDesktop() = default;

        bool EnsureDataDirectory() override;
        bool AcquireDiscImage(std::string& outPath) override;

    private:
        cr::platform::IPlatform& mPlatform;
    };
}
