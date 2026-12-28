#ifndef CR_LOG_RING_HPP
#define CR_LOG_RING_HPP

#include "cr/platform/common/output.hpp"

#include <filesystem>
#include <string>
#include <string_view>

#ifndef __SWITCH__
#include <spdlog/common.h>
#endif

namespace cr::log_ring {
    void record(std::string_view line);

    void copyTo(const std::filesystem::path &file);

    std::string text();

    void write(platform::common::Output &output);

#ifndef __SWITCH__
    spdlog::sink_ptr sink();
#endif
}

#endif
