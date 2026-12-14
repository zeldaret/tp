#ifndef CR_UI_CREACT_BACKEND_HPP
#define CR_UI_CREACT_BACKEND_HPP

#include <creact/creact.hpp>

#include <string>

namespace cr::ui {
    struct Insets {
        float top = 0.0f;
        float right = 0.0f;
        float bottom = 0.0f;
        float left = 0.0f;

        bool operator==(const Insets &other) const {
            return top == other.top && right == other.right && bottom == other.bottom && left == other.left;
        }
    };

    struct SurfaceMetrics {
        int logicalWidth = 0;
        int logicalHeight = 0;
        float scale = 1.0f;
        float windowDensity = 1.0f;
        Insets safeArea{};

        bool valid() const { return logicalWidth > 0 && logicalHeight > 0; }

        bool operator==(const SurfaceMetrics &other) const {
            return logicalWidth == other.logicalWidth && logicalHeight == other.logicalHeight &&
                   scale == other.scale && windowDensity == other.windowDensity && safeArea == other.safeArea;
        }

        bool operator!=(const SurfaceMetrics &other) const { return !(*this == other); }
    };

    SurfaceMetrics readSurfaceMetrics(float uiScale);

    float readDisplayRefreshRate();

    float readDisplayContentScale();

    bool describeRainfallBackend(creact::Host::CreateInfo &info, std::string &error);
} // namespace cr::ui

#endif
