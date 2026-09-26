#pragma once

#include "cr/boot/assets/iasset_source.hpp"
#include "cr/platform/iplatform.hpp"

#include <string>

namespace cr::boot::assets::impl {
    class AssetSourceIOS : public cr::boot::assets::IAssetSource {
    public:
        explicit AssetSourceIOS(cr::platform::IPlatform& platform);
        ~AssetSourceIOS() override;

        bool EnsureDataDirectory() override;
        bool AcquireDiscImage(std::string& outPath) override;

    private:
        void ReleaseScopedAccess();

        cr::platform::IPlatform& mPlatform;
        void* mScopedUrl = nullptr;
    };
}
