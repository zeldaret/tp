#pragma once

#include <memory>
#include "cr/platform/iplatform.hpp"

namespace cr::platform {
    std::unique_ptr<IPlatform> CreatePlatform();
}