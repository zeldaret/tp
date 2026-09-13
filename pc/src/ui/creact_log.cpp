#include "cr/ui/creact_log.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <creact/creact.hpp>

namespace cr::ui {

namespace {
void forwardCreactLog(creact_log_level level, const char* message) {
    if (!message)
        return;
    switch (level) {
    case CREACT_LOG_LEVEL_ERROR:
        LOG_ERROR("creact: {}", message);
        break;
    case CREACT_LOG_LEVEL_WARN:
        LOG_WARN("creact: {}", message);
        break;
    case CREACT_LOG_LEVEL_DEBUG:
        LOG_DEBUG("creact: {}", message);
        break;
    default:
        LOG_INFO("creact: {}", message);
        break;
    }
}
}  // namespace

void installCreactLogBridge() {
    creact::setLogSink(&forwardCreactLog);
}

}  // namespace cr::ui
