#pragma once

#include "esfa/interface/registry.hpp"

#include <string>

namespace cr::assets {
    extern esfa::interface::Registry registry;

    bool setup(const std::string& disc_location);
    const std::string& failureReason();
}

namespace cr::boot::assets {
    bool IsValidDiscImage(const char* path);
}
