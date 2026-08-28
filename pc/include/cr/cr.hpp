#pragma once

#include "rainfall/render/rf/rf_renderer.h"
#include <string>

namespace cr {
    namespace debug {
        void install_crash_handler();
        void crash_log_capture(const char* line);
        void install_emergency_exit();
    }

    namespace rf {
        RFRendererConfig init_config(std::string& cache_dir, std::string& backend);
        void init_card();
        void init_module();
        void flush_deferred_module_unloads();

        namespace input {
            void tick();
            void init();
            void rcv_events(void* event);
        }
    }

    namespace assets {
        bool setup(const std::string& disc_location);
    }
}
