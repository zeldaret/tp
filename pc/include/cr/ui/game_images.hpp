#ifndef CR_UI_GAME_IMAGES_HPP
#define CR_UI_GAME_IMAGES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class JKRHeap;

namespace cr::ui::gameImages {
    struct BuiltImage {
        std::string name;
        std::vector<std::uint8_t> png;
    };

    bool handles(std::string_view path);

    bool read(std::string_view path, std::vector<std::uint8_t> &png);

    bool buildPending();

    std::vector<std::string> takeFinished();
}

#endif
