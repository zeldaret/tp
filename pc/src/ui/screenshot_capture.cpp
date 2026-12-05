#include "cr/ui/screenshots.hpp"

#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "rainfall/render/rf/renderer.h"

namespace cr::ui::screenshots {
    namespace {
        void onCaptured(const unsigned char *rgba, int width, int height, void *) {
            if (!rgba || width <= 0 || height <= 0)
                return;

            store(width, height, std::vector<std::uint8_t>(rgba, rgba + static_cast<size_t>(width) * height * 4));
        }
    }

    void capture() {
        if (!rainfall::renderer::requestScreenshot(&onCaptured, nullptr))
            LOG_WARN("screenshot not taken: the renderer is busy or cannot capture");
    }
}
