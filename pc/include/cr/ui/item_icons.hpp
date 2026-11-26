#ifndef CR_UI_ITEM_ICONS_HPP
#define CR_UI_ITEM_ICONS_HPP

#include "cr/ui/game_images.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace cr::ui::itemIcons {
    inline constexpr std::string_view kPrefix = "game/items/";

    std::vector<gameImages::BuiltImage> build(JKRHeap *heap, const std::vector<std::string> &names);
}

#endif
