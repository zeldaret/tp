#ifndef CR_REPORT_CRASH_TRACE_HPP
#define CR_REPORT_CRASH_TRACE_HPP

#include <filesystem>
#include <string>

namespace cr::report::crash_trace {
    void nameFrames(const std::filesystem::path &folder);

    std::string details(const std::filesystem::path &folder);
}

#endif
