#ifndef CR_MOD_RUNNING_MOD_HPP
#define CR_MOD_RUNNING_MOD_HPP

#include <string_view>

namespace cr::mod::running {
    struct RunningMod {
        const char *id = "";
        bool starting = false;
    };

#if PC_MOD

    void enter(std::string_view modId);

    void leave();

    RunningMod current();

    class RunScope {
    public:
        explicit RunScope(std::string_view modId) { enter(modId); }
        ~RunScope() { leave(); }

        RunScope(const RunScope &) = delete;

        RunScope &operator=(const RunScope &) = delete;
    };

    class StartScope {
    public:
        StartScope();

        ~StartScope();

        StartScope(const StartScope &) = delete;

        StartScope &operator=(const StartScope &) = delete;

    private:
        bool outerStarting_;
    };

#else

    inline RunningMod current() {
        return {};
    }

#endif
}

#endif
