#ifndef CR_CORE_VERSION_HPP
#define CR_CORE_VERSION_HPP

#include <array>
#include <string_view>

namespace cr::version {
    using Version = std::array<int, 3>;

    Version parse(std::string_view text);

    bool isValid(const Version &version);
}

#endif
