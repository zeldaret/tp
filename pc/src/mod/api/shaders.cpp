#include "cr/mod/api/shaders.hpp"

#include "cr/mod/context.hpp"
#include "cr/utility/log.hpp"
#include <rainfall/render/gpu/gpu_pipeline.h>

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

CR_FILENAME_LOGGER();

namespace cr::mod::api {
namespace {

std::vector<CustomShaderEntry> s_shaders;
std::unordered_map<std::string, size_t> s_shaderByName;
std::shared_mutex s_shaderMutex;

void reindexNames() {
    s_shaderByName.clear();
    for (size_t i = 0; i < s_shaders.size(); ++i) {
        s_shaderByName[s_shaders[i].name] = i;
    }
}

} // namespace

ShaderManager &ShaderManager::instance() {
    static ShaderManager s_instance;
    return s_instance;
}

int ShaderManager::count() const {
    std::shared_lock lock(s_shaderMutex);
    return static_cast<int>(s_shaders.size());
}

const char *ShaderManager::name(int index) const {
    std::shared_lock lock(s_shaderMutex);
    if (index >= 0 && index < static_cast<int>(s_shaders.size())) {
        return s_shaders[index].name.c_str();
    }
    return nullptr;
}

bool ShaderManager::isVertex(int index) const {
    std::shared_lock lock(s_shaderMutex);
    if (index >= 0 && index < static_cast<int>(s_shaders.size())) {
        return s_shaders[index].type == ShaderType::Vertex;
    }
    return false;
}

bool ShaderManager::isEnabled(int index) const {
    std::shared_lock lock(s_shaderMutex);
    if (index >= 0 && index < static_cast<int>(s_shaders.size())) {
        return s_shaders[index].enabled;
    }
    return false;
}

void ShaderManager::setEnabled(int index, bool enabled) {
    std::unique_lock lock(s_shaderMutex);
    if (index >= 0 && index < static_cast<int>(s_shaders.size())) {
        s_shaders[index].enabled = enabled;
    }
}

bool ShaderManager::setEnabledByName(const char *name, bool enabled) {
    if (!name) return false;
    std::unique_lock lock(s_shaderMutex);
    auto it = s_shaderByName.find(name);
    if (it == s_shaderByName.end()) return false;
    s_shaders[it->second].enabled = enabled;
    return true;
}

int ShaderManager::findByName(const char *name) const {
    if (!name) return -1;
    std::shared_lock lock(s_shaderMutex);
    auto it = s_shaderByName.find(name);
    if (it != s_shaderByName.end()) {
        return static_cast<int>(it->second);
    }
    return -1;
}

void ShaderManager::apply() {
    std::string combinedVS;
    std::string combinedFS;
    bool anyEnabled = false;

    {
        std::shared_lock lock(s_shaderMutex);
        for (const auto &entry : s_shaders) {
            if (entry.enabled) {
                anyEnabled = true;
                if (entry.type == ShaderType::Vertex) {
                    combinedVS += "{\n" + entry.source + "\n}\n";
                } else {
                    combinedFS += "{\n" + entry.source + "\n}\n";
                }
            }
        }
    }

    if (anyEnabled) {
        rainfall::gpu::setCustomHLSLSources(combinedVS.c_str(), combinedFS.c_str());
    } else {
        rainfall::gpu::setCustomHLSLSources(nullptr, nullptr);
    }
}

void ShaderManager::reload() {
    apply();
}

int ShaderManager::registerSource(std::string_view modId, const char *name, const char *source, bool vertex) {
    if (!name || !source) return -1;
    CustomShaderEntry entry{};
    entry.name = name;
    entry.source = source;
    entry.modId = modId.empty() ? std::string(activeModId()) : std::string(modId);
    entry.type = vertex ? ShaderType::Vertex : ShaderType::Fragment;
    entry.enabled = true;

    std::unique_lock lock(s_shaderMutex);
    auto it = s_shaderByName.find(name);
    if (it != s_shaderByName.end()) {
        s_shaders[it->second] = entry;
        return static_cast<int>(it->second);
    }
    const size_t newIdx = s_shaders.size();
    s_shaders.push_back(entry);
    s_shaderByName[name] = newIdx;
    return static_cast<int>(newIdx);
}

void ShaderManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    bool hadActive = false;
    {
        std::unique_lock lock(s_shaderMutex);
        hadActive = std::any_of(s_shaders.begin(), s_shaders.end(), [modId](const auto& s) {
            return s.modId == modId && s.enabled;
        });

        std::erase_if(s_shaders, [modId](const auto& s) {
            return s.modId == modId;
        });
        reindexNames();
    }

    if (hadActive) {
        apply();
    }
}

void ShaderManager::shutdown() {
    {
        std::unique_lock lock(s_shaderMutex);
        s_shaders.clear();
        s_shaderByName.clear();
    }
    rainfall::gpu::setCustomHLSLSources(nullptr, nullptr);
}

int openCourageShaders(lua_State *L) {
    sol::state_view lua(L);
    sol::table shaders = lua.create_table();

    shaders["count"] = []() -> int {
        return ShaderManager::instance().count();
    };

    shaders["name"] = [](int index) -> const char* {
        return ShaderManager::instance().name(index);
    };

    shaders["is_vertex"] = [](int index) -> bool {
        return ShaderManager::instance().isVertex(index);
    };

    shaders["is_enabled"] = [](int index) -> bool {
        return ShaderManager::instance().isEnabled(index);
    };

    shaders["set_enabled"] = [](const char* name, bool enabled) -> bool {
        return ShaderManager::instance().setEnabledByName(name, enabled);
    };

    shaders["apply"] = []() {
        ShaderManager::instance().apply();
    };

    shaders["reload"] = []() {
        ShaderManager::instance().reload();
    };

    shaders["register_fragment"] = [](sol::this_state s, const char* name, const char* source) -> int {
        return ShaderManager::instance().registerSource("", name, source, false) + 1;
    };

    shaders["register_vertex"] = [](sol::this_state s, const char* name, const char* source) -> int {
        return ShaderManager::instance().registerSource("", name, source, true) + 1;
    };

    shaders["list"] = [](sol::this_state s) -> sol::table {
        sol::state_view l(s);
        int count = ShaderManager::instance().count();
        sol::table list = l.create_table(count, 0);
        for (int i = 0; i < count; ++i) {
            sol::table item = l.create_table(0, 3);
            const char* n = ShaderManager::instance().name(i);
            item["name"] = n ? n : "";
            item["vertex"] = ShaderManager::instance().isVertex(i);
            item["enabled"] = ShaderManager::instance().isEnabled(i);
            list[i + 1] = item;
        }
        return list;
    };

    sol::stack::push(L, shaders);
    return 1;
}

} // namespace cr::mod::api

