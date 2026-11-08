#ifndef CR_MOD_HOOKS_HPP
#define CR_MOD_HOOKS_HPP

#include <augment/augment.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace cr::mod::hooks {
    enum class Phase {
        Before,
        After,
        Replace,
    };

    struct LuaHook {
        std::string symbol;
        Phase phase = Phase::Before;
        int fnRef = -1;
        int priority = 0;
        std::string tag;
    };

    std::optional<Phase> parsePhase(std::string_view name);

    int add(std::string_view modId, LuaHook hook, std::string &error);

    bool remove(int id, std::string_view requester);

    void releaseMod(std::string_view modId);

    void releaseAll(bool stateAlive);

    void reprioritize();

    void flush();

    AugmentCtx *currentCtx();

    std::string_view currentSymbol();

    void **currentArgs();
    int currentArgCount();

    void setAvailable(bool available);

    bool blocked(std::string_view symbol);

    std::optional<std::string> symbolOf(std::string_view name);
}

#endif
