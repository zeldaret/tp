#ifndef CR_UI_THEMES_RUNTIME_HPP
#define CR_UI_THEMES_RUNTIME_HPP

#include "cr/ui/themes/theme.hpp"

#include <string_view>

namespace cr::ui::themes {
    const Theme *active();

    std::string_view activeId();

    bool openOverlay();

    bool openDefault();

    void configureOverlay();

    void switchTo(const Theme &theme);

    bool recoverFromCrash(std::string_view reason);
}

#endif
