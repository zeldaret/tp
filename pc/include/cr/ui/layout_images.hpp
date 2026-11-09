#ifndef CR_UI_LAYOUT_IMAGES_HPP
#define CR_UI_LAYOUT_IMAGES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cr::ui::layoutImages {
    inline constexpr std::string_view kPrefix = "game/blo/";

    bool read(std::string_view path, std::vector<std::uint8_t> &png);

    bool buildPending();

    std::vector<std::string> takeFinished();
}

#endif
