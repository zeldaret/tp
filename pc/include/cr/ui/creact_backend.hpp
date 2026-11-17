#ifndef CR_UI_CREACT_BACKEND_HPP
#define CR_UI_CREACT_BACKEND_HPP

#include <creact/creact.hpp>

#include <string>

namespace cr::ui {
    struct SurfaceMetrics {
        int logicalWidth = 0;
        int logicalHeight = 0;
        float scale = 1.0f;
        float windowDensity = 1.0f;

        bool valid() const { return logicalWidth > 0 && logicalHeight > 0; }

        bool operator==(const SurfaceMetrics &other) const {
            return logicalWidth == other.logicalWidth && logicalHeight == other.logicalHeight &&
                   scale == other.scale && windowDensity == other.windowDensity;
        }

        bool operator!=(const SurfaceMetrics &other) const { return !(*this == other); }
    };

    SurfaceMetrics readSurfaceMetrics(float uiScale);

    float readDisplayRefreshRate();

    bool describeRainfallBackend(creact::Host::CreateInfo &info, std::string &error);
} // namespace cr::ui

#endif
