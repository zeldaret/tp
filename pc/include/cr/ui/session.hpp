#ifndef CR_UI_SESSION_HPP
#define CR_UI_SESSION_HPP

namespace cr::ui {
    enum class Phase {
        Boot,
        Game,
    };

    Phase phase();

    void enterGame();

    void leaveGame();

    bool exitRequested();

    void requestExit();
} // namespace cr::ui

#endif
