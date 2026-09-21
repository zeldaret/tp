#pragma once

#ifndef CR_VIEWPORT_H
#define CR_VIEWPORT_H

namespace cr::render::viewport {

    /**
     * Gets the difference of pixels between half the current
     * width and half the game's base width.
     *
     * @return The height's pixel difference
     */
    float getPixelWidthCorrection();

    /**
     * Gets the difference of pixels between half the current
     * height and half the game's base height.
     *
     * @return The height's pixel difference
     */
    float getPixelHeightCorrection();
}

#endif // CR_VIEWPORT_H