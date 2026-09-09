#pragma once

#include <memory>
#include "cr/boot/assets/iasset_source.hpp"

namespace cr::platform {
    class IPlatform;
}

namespace cr::boot::assets {
    std::unique_ptr<IAssetSource> CreateAssetSource(cr::platform::IPlatform& platform);
}
