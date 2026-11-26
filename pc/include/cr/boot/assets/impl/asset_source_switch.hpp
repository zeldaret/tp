#pragma once

#include "cr/boot/assets/iasset_source.hpp"
#include "cr/platform/iplatform.hpp"

#include <string>

namespace cr::boot::assets::impl {
    class AssetSourceSwitch : public cr::boot::assets::IAssetSource {
    public:
        explicit AssetSourceSwitch(cr::platform::IPlatform& platform);
        ~AssetSourceSwitch() override = default;

        bool EnsureDataDirectory() override;
        bool AcquireDiscImage(std::string& outPath) override;
        void ShowConversionProgress(std::size_t processed, std::size_t total) override;
        void HideConversionProgress() override;

    private:
        cr::platform::IPlatform& mPlatform;
        bool mConsoleReady = false;
    };
}
