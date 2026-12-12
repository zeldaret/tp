#ifndef CR_MODBROWSER_IMAGES_HPP
#define CR_MODBROWSER_IMAGES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cr::modbrowser::images {
    inline constexpr std::string_view kPrefix = "modimages/";

    bool handles(std::string_view path);

    bool read(std::string_view path, std::vector<std::uint8_t> &bytes);

    std::vector<std::string> takeFinished();

    void shutdown();
}

#endif
