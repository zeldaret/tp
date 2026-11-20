#ifndef CR_MOD_API_RES_REDIRECT_HPP
#define CR_MOD_API_RES_REDIRECT_HPP

#include "cr/mod/module.hpp"

#include <string_view>

struct lua_State;

namespace cr::mod::api {

class ResRedirectManager : public IModModule {
public:
    static ResRedirectManager &instance();

    void install();
    void update();
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }
    void onUpdate() override { update(); }

    bool set(const char* dstArc, int dstIndex, const char* srcArc, int srcIndex);
    bool clear(const char* dstArc, int dstIndex);
    bool ready(const char* dstArc, int dstIndex);
    void clearAll();
    void releaseMod(std::string_view modId);

    void* onGetRes(const char* arcName, int index);

private:
    ResRedirectManager() = default;
};

} // namespace cr::mod::api

#endif // CR_MOD_API_RES_REDIRECT_HPP
