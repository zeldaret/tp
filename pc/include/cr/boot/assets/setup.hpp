#pragma once

#include <string>

namespace cr::assets {
    bool setup(const std::string& disc_location);
}

namespace cr::boot::assets {
    bool IsValidDiscImage(const char* path);
}
