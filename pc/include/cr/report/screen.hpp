#ifndef CR_REPORT_SCREEN_HPP
#define CR_REPORT_SCREEN_HPP

#include <cstdint>
#include <string_view>
#include <vector>

namespace cr::report::screen {
    inline constexpr std::string_view kImageName = "report/screen.png";

    void capture();

    std::vector<std::uint8_t> png();

    int revision();

    bool takeChanged();
}

#endif
