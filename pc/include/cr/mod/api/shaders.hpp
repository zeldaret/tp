#ifndef CR_MOD_API_SHADERS_HPP
#define CR_MOD_API_SHADERS_HPP

#include "cr/mod/module.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct lua_State;

namespace cr::mod::api {

enum class ShaderType {
    Fragment,
    Vertex
};

struct CustomShaderEntry {
    std::string name;
    std::string source;
    std::string modId;
    ShaderType type = ShaderType::Fragment;
    bool enabled = true;
};

class ShaderManager : public IModModule {
public:
    static ShaderManager &instance();

    int count() const;
    const char *name(int index) const;
    bool isVertex(int index) const;
    bool isEnabled(int index) const;
    void setEnabled(int index, bool enabled);
    bool setEnabledByName(const char *name, bool enabled);
    int findByName(const char *name) const;

    void apply();
    void reload();
    int registerSource(std::string_view modId, const char *name, const char *source, bool vertex);

    void releaseMod(std::string_view modId);
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }

private:
    ShaderManager() = default;
};

int openCourageShaders(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_SHADERS_HPP

