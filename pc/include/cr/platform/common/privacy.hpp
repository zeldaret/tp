#pragma once

#include "cr/platform/common/output.hpp"

#include <string>
#include <string_view>

namespace cr::platform::common::privacy {
    void rememberUser();

    void writeRedacted(Output &output, std::string_view text);

    std::string redact(std::string_view text);
}
