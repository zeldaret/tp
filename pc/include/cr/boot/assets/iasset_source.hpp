#pragma once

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
    };
}
