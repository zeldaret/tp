#include "cr/core/service_locator.hpp"

namespace {
    cr::platform::IPlatform* sPlatform = nullptr;
}

namespace cr::core::service_locator {
    cr::platform::IPlatform* GetPlatform() {
        if(sPlatform == nullptr) {
            LOG_ERROR("Platform has not been provided to service locator yet!");
        }
        
        return sPlatform;
    }

    void ProvidePlatform(cr::platform::IPlatform* platform) {
        sPlatform = platform;
    }
}
