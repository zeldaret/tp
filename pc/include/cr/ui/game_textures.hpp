#ifndef CR_UI_GAME_TEXTURES_HPP
#define CR_UI_GAME_TEXTURES_HPP

#include "JSystem/JUtility/JUTTexture.h"

#include <cstdint>
#include <vector>

namespace cr::ui::gameTextures {
    struct Image {
        int width = 0;
        int height = 0;
        std::vector<std::uint8_t> rgba;
    };

    Image decode(const ResTIMG *timg);

    Image shrink(const Image &image, int maxWidth);

    std::vector<std::uint8_t> encodePng(const Image &image);
}

#endif
