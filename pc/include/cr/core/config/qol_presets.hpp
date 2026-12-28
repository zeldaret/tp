#pragma once

#ifndef CR_CORE_CONFIG_QOL_PRESETS_HPP
#define CR_CORE_CONFIG_QOL_PRESETS_HPP

namespace cr::config {
    enum class QolPreset {
        Original = 0,
        WiiU = 1,
        CourageReborn = 2,
        Custom = 3,
    };

    void applyQolPreset(QolPreset preset);
    bool belongsToQolPreset(const void *target);
}

#endif
