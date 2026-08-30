#pragma once

#include "rainfall/render/rf/rf_renderer.h"
#include <string>

namespace cr {
    namespace rf {
        RFRendererConfig initConfig(std::string& cache_dir, std::string& backend);
        void initCard();

        namespace input {
            void tick();
            void init();
            void rcvEvents(void* event);
        }
    }

    namespace assets {
        bool setup(const std::string& disc_location);
    }
}
