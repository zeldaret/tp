#ifndef CR_UI_LAYOUT_IMAGES_HPP
#define CR_UI_LAYOUT_IMAGES_HPP

#include "cr/ui/game_images.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace cr::ui::layoutImages {
    inline constexpr std::string_view kPrefix = "game/blo/";

    std::vector<gameImages::BuiltImage> build(JKRHeap *heap, const std::vector<std::string> &names);
}

#endif
