#ifndef CR_UI_ITEM_ICONS_HPP
#define CR_UI_ITEM_ICONS_HPP

#include <cstdint>
#include <string_view>
#include <vector>

namespace cr::ui::itemIcons {
    inline constexpr std::string_view kPrefix = "game/items/";

    bool read(std::string_view name, std::vector<std::uint8_t> &png);
}

#endif
