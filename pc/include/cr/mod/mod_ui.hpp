#ifndef CR_MOD_MOD_UI_HPP
#define CR_MOD_MOD_UI_HPP

#include <string>
#include <string_view>
#include <vector>

struct lua_State;

namespace cr::mod::modui {
    enum class ShowResult {
        Shown,
        Queued,
        NoBundle,
    };

    enum class ItemResult {
        Added,
        Replaced,
        LimitReached,
    };

    ShowResult showPanel(std::string_view modId);

    bool hidePanel(std::string_view modId);

    ShowResult showPopup(std::string_view modId);

    bool hidePopup(std::string_view modId);

    bool panelShown(std::string_view modId);

    bool validModId(std::string_view modId);

    bool popupShown(std::string_view modId);

    void showToast(std::string_view modId, std::string_view title, std::string_view detail, std::string_view tone);

    void setState(std::string_view modId, std::string_view json);

    const std::string *findState(std::string_view modId);

    ItemResult registerItem(std::string_view modId, std::string_view id, std::string_view label,
                            std::string_view hint, std::string_view scope);

    bool unregisterItem(std::string_view modId, std::string_view id);

    void unregisterItems(std::string_view modId);

    void registerModules();

    void deliverQueued();

    void releaseMod(std::string_view modId);

    void reset();

    int openCourageUi(lua_State *L);

    int openCourageSettings(lua_State *L);
}

#endif
