#ifndef CR_UI_QR_CODES_HPP
#define CR_UI_QR_CODES_HPP

#include <cstdint>
#include <string_view>
#include <vector>

namespace cr::ui::qrCodes {
    inline constexpr std::string_view kPrefix = "qr/";

    bool handles(std::string_view path);

    bool read(std::string_view path, std::vector<std::uint8_t> &png);
}

#endif
