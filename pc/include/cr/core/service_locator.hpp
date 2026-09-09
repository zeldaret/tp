#pragma once

#include "cr/platform/iplatform.hpp"

// While being simple, it is very handy to make the platform specific implementation available globally
namespace cr::core::service_locator {
    cr::platform::IPlatform* GetPlatform();
    void ProvidePlatform(cr::platform::IPlatform* platform);
}
