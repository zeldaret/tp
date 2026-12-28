#ifndef CR_UI_SETUP_HPP
#define CR_UI_SETUP_HPP

#include "cr/boot/assets/setup.hpp"

#include <string>

namespace cr::ui::setup {
    enum class Step {
        Idle,
        Pick,
        ChooseMode,
        Extracting,
        Converting,
        Done,
        Error,
        Finished,
    };

    struct State {
        Step step = Step::Idle;
        std::string path;
        bool isFolder = false;
        int done = 0;
        int total = 0;
        assets::InstallError error = assets::InstallError::None;
        int revision = 0;
    };

    void begin();

    bool finished();

    State state();

    void browse();

    void browseFolder();

    void back();

    void extract(const std::string &path, int mode = -1);

    void finish();
} // namespace cr::ui::setup

#endif
