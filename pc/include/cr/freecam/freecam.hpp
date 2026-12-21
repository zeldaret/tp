#pragma once

struct view_class;
class fopAc_ac_c;

namespace cr::freecam {
    struct Position {
        float x;
        float y;
        float z;
    };

    void enable();
    void disable();
    void setEnabled(bool enabled);
    bool active();
    Position position();

    void update(float dt);

    void requestMenu();
    bool consumeMenuRequest();

    void apply(view_class &view);

    bool hidesHud();
    bool freezesActor(const fopAc_ac_c *actor);
    bool freezesWorld();
    bool drivesPlayerControls();
    short viewAngleY();
}
