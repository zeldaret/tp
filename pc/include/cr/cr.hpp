#pragma once

#include "esfa/interface/registry.hpp"
#include "rainfall/render/rf/rf_renderer.h"
#include <string>

namespace cr {
    namespace debug {
        void installCrashHandler();
        void crashLogCapture(const char* line);
        void installEmergencyExit();
    }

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
        extern esfa::interface::Registry registry;
        bool setup(const std::string& disc_location);
    }
}
