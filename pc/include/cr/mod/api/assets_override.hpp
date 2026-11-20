#ifndef CR_MOD_API_ASSETS_OVERRIDE_HPP
#define CR_MOD_API_ASSETS_OVERRIDE_HPP

#include "cr/mod/module.hpp"

#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace cr::mod::api {

class AssetsOverrideManager : public IModModule {
public:
    static AssetsOverrideManager &instance();

    bool setOverride(const char* virtualPath, const char* realPath);
    bool clearOverride(const char* virtualPath);
    bool lookup(const char* virtualPath, char* outPath, unsigned outSize);
    std::vector<std::tuple<std::string, std::string, std::string>> snapshot();

    void clearAll();
    void releaseMod(std::string_view modId);
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { clearAll(); }

private:
    AssetsOverrideManager() = default;
};

} // namespace cr::mod::api

#endif // CR_MOD_API_ASSETS_OVERRIDE_HPP
