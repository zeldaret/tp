#ifndef CR_UI_STICK_NAVIGATION_HPP
#define CR_UI_STICK_NAVIGATION_HPP

#include <creact/creact_event.h>

#include <cstdint>
#include <vector>

namespace cr::ui {
    class StickNavigation {
    public:
        static bool handles(const creact_event &event);

        std::vector<creact_event> update(const creact_event &event, bool menuActive);

    private:
        int direction() const;

        int deflection(int button) const;

        std::uint32_t device_ = 0;
        int x_ = 0;
        int y_ = 0;
        int held_ = CREACT_GAMEPAD_BUTTON_INVALID;
        bool waitForCenter_ = false;
    };
} // namespace cr::ui

#endif
