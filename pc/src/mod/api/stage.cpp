#include "cr/mod/api/stage.hpp"

#include <algorithm>

namespace cr::mod::api {

StageManager &StageManager::instance() {
    static StageManager s_instance;
    return s_instance;
}

bool StageManager::registerStage(StageDefinition def) {
    if (def.name.empty()) return false;
    m_stages[def.name] = std::move(def);
    return true;
}

bool StageManager::unregisterStage(std::string_view name) {
    auto it = m_stages.find(name);
    if (it != m_stages.end()) {
        m_stages.erase(it);
        return true;
    }
    return false;
}

const StageDefinition *StageManager::findStage(std::string_view name) const {
    auto it = m_stages.find(name);
    if (it != m_stages.end()) {
        return &it->second;
    }
    return nullptr;
}

bool StageManager::hasStage(std::string_view name) const {
    return m_stages.find(name) != m_stages.end();
}

void StageManager::releaseMod(std::string_view modId) {
    for (auto it = m_stages.begin(); it != m_stages.end();) {
        if (it->second.modId == modId) {
            it = m_stages.erase(it);
        } else {
            ++it;
        }
    }
}

void StageManager::clearAll() {
    m_stages.clear();
}

} // namespace cr::mod::api

