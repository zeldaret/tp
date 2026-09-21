#include "cr/core/render/viewport.hpp"
#include "m_Do/m_Do_graphic.h"
#include "rainfall/render/rf/renderer.h"

#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

namespace cr::render::viewport {

float getPixelWidthCorrection() {
    return (FB_WIDTH / 2.0f) - (FB_WIDTH_BASE / 2.0f);
}

float getPixelHeightCorrection() {
    return (FB_HEIGHT / 2.0f) - (FB_HEIGHT_BASE / 2.0f);
}

}
