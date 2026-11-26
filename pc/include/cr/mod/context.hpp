#ifndef CR_MOD_CONTEXT_HPP
#define CR_MOD_CONTEXT_HPP

#include <string>
#include <string_view>

namespace cr::mod {
    using ReleaseHandler = void (*)(std::string_view modId);

    void pushContext(std::string_view modId);

    void popContext();

    const std::string &activeModId();

    class ModScope {
    public:
        explicit ModScope(std::string_view modId) { pushContext(modId); }
        ~ModScope() { popContext(); }

        ModScope(const ModScope &) = delete;

        ModScope &operator=(const ModScope &) = delete;
    };

    void addReleaseHandler(ReleaseHandler handler);

    void releaseMod(std::string_view modId);

    void bindMainThread();

    bool onMainThread();
}

#endif
