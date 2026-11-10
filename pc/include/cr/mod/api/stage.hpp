#ifndef CR_MOD_API_STAGE_HPP
#define CR_MOD_API_STAGE_HPP

#include "cr/mod/module.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace cr::mod::api {

struct TransparentStringHash {
    using is_transparent = void;
    size_t operator()(std::string_view sv) const {
        return std::hash<std::string_view>{}(sv);
    }
};

struct StageDefinition {
    std::string name;
    std::string title;
    std::string arcPath;
    std::string modId;
    std::unordered_map<int, uint32_t> roomHeaps;
    bool darkWorld = false;
    int defaultCamera = 0;
};

class StageManager : public IModModule {
public:
    static StageManager &instance();

    bool registerStage(StageDefinition def);
    bool unregisterStage(std::string_view name);
    const StageDefinition *findStage(std::string_view name) const;
    bool hasStage(std::string_view name) const;
    const std::unordered_map<std::string, StageDefinition, TransparentStringHash, std::equal_to<>> &stages() const {
        return m_stages;
    }

    void releaseMod(std::string_view modId);
    void clearAll();

    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { clearAll(); }

private:
    StageManager() = default;
    std::unordered_map<std::string, StageDefinition, TransparentStringHash, std::equal_to<>> m_stages;
};

} // namespace cr::mod::api

#endif // CR_MOD_API_STAGE_HPP

