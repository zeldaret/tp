#pragma once

#include <cstddef>
#include <string>

namespace cr::platform {
    class IPlatform;
}

namespace cr::boot::assets {
    class IAssetSource {
    public:
        virtual ~IAssetSource() = default;

        virtual bool EnsureDataDirectory() = 0;
        virtual bool AcquireDiscImage(std::string& outPath) = 0;
        virtual void ShowConversionProgress(std::size_t processed, std::size_t total) {
            (void)processed;
            (void)total;
        }
        virtual void HideConversionProgress() {}
    };
}
