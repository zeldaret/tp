#ifndef CR_UI_SESSION_HPP
#define CR_UI_SESSION_HPP

namespace cr::ui {
    enum class Phase {
        Boot,
        Crash,
        Game,
    };

    Phase phase();

    void showCrash();

    void hideCrash();

    void enterGame();

    void leaveGame();

    bool exitRequested();

    void requestExit();
} // namespace cr::ui

#endif
