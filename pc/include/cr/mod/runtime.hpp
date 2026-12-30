#ifndef CR_MOD_RUNTIME_HPP
#define CR_MOD_RUNTIME_HPP

#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace cr::mod {
    enum class Kind {
        Code,
        Asset,
        Mixed,
    };

    struct ModInfo {
        std::string id;
        std::string name;
        std::string author;
        std::string version;
        std::string description;
        std::string rootPath;
        std::string error;
        std::vector<std::string> conflicts;
        std::vector<std::string> dependencies;
        Kind kind = Kind::Code;
        int loadOrder = 0;
        bool enabled = true;
        bool needsRestart = false;
    };

    using ChangedListener = std::function<void()>;

    struct ModUiPanel {
        std::string modId;
        std::string title;
        bool popup = false;
    };

    struct ModUiItem {
        std::string id;
        std::string modId;
        std::string label;
        std::string hint;
        std::string scope;
    };

    enum class UiEventType {
        Show,
        Hide,
        PopupShow,
        PopupHide,
        State,
        Toast,
    };

    struct UiEvent {
        UiEventType type = UiEventType::Hide;
        std::string modId;
        std::string stateJson;
        std::string title;
        std::string detail;
        std::string tone;
    };

    using UiEventSink = std::function<void(const UiEvent &event)>;

#if PC_MOD

    void init();

    void tickIdle(float dt);

    void preFrame(float dt);

    void postFrame();

    void shutdown();

    bool gameReady();

    std::vector<ModInfo> listMods();

    void requestSetEnabled(std::string_view id, bool enabled);

    bool disableBeforeStart(std::string_view id);

    void requestUninstall(std::string_view id);

    void requestReplace(std::string_view id, const std::filesystem::path &stagedFile, std::string_view fileName);

    void requestSetLoadOrder(std::vector<std::string> orderedIds);

    void requestReload();

    int subscribeChanged(ChangedListener listener);

    void unsubscribeChanged(int token);

    std::vector<ModUiPanel> uiPanels();

    std::vector<ModUiItem> uiItems();

    bool uiReadBundle(std::string_view modId, bool popup, std::string &out);

    std::string uiStateJson(std::string_view modId);

    std::vector<std::string> uiTakePendingShows();

    void uiShow(std::string_view modId);

    void uiHide();

    void uiShowPopup(std::string_view modId);

    void uiHidePopup(std::string_view modId);

    bool uiHasActivePopups();

    std::vector<std::string> uiActivePopups();

    std::string uiActivePanel();

    void uiEmit(std::string_view modId, std::string_view action, std::string dataJson);

    void uiSelectItem(std::string_view id);

    int subscribeUiEvents(UiEventSink sink);

    void unsubscribeUiEvents(int token);

#else

    inline void init() {
    }
    inline void tickIdle(float) {
    }
    inline void preFrame(float) {
    }
    inline void postFrame() {
    }
    inline void shutdown() {
    }

    inline bool gameReady() {
        return false;
    }

    inline std::vector<ModInfo> listMods() {
        return {};
    }

    inline void requestSetEnabled(std::string_view, bool) {
    }
    inline bool disableBeforeStart(std::string_view) {
        return false;
    }
    inline void requestUninstall(std::string_view) {
    }
    inline void requestReplace(std::string_view, const std::filesystem::path &, std::string_view) {
    }
    inline void requestSetLoadOrder(std::vector<std::string>) {
    }
    inline void requestReload() {
    }

    inline int subscribeChanged(ChangedListener) {
        return 0;
    }

    inline void unsubscribeChanged(int) {
    }

    inline std::vector<ModUiPanel> uiPanels() {
        return {};
    }

    inline std::vector<ModUiItem> uiItems() {
        return {};
    }

    inline bool uiReadBundle(std::string_view, bool, std::string &) {
        return false;
    }

    inline std::string uiStateJson(std::string_view) {
        return "{}";
    }

    inline std::vector<std::string> uiTakePendingShows() {
        return {};
    }

    inline void uiShow(std::string_view) {
    }
    inline void uiHide() {
    }
    inline void uiShowPopup(std::string_view) {
    }
    inline void uiHidePopup(std::string_view) {
    }
    inline bool uiHasActivePopups() {
        return false;
    }

    inline std::vector<std::string> uiActivePopups() {
        return {};
    }
    inline std::string uiActivePanel() {
        return {};
    }
    inline void uiEmit(std::string_view, std::string_view, std::string) {
    }
    inline void uiSelectItem(std::string_view) {
    }

    inline int subscribeUiEvents(UiEventSink) {
        return 0;
    }

    inline void unsubscribeUiEvents(int) {
    }

#endif
}

#endif
