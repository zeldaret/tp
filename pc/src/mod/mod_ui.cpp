#include "cr/mod/mod_ui.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/host.hpp"
#include "cr/mod/registry.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <petrichor/luau.h>
#include <petrichor/petrichor.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <system_error>
#include <utility>

namespace cr::mod {
    namespace fs = std::filesystem;

    namespace modui {
        namespace {
            constexpr std::size_t kMaxQueuedEmits = 256;
            constexpr std::size_t kMaxItemsPerMod = 16;
            constexpr std::size_t kMaxPendingToasts = 8;
            constexpr std::uintmax_t kMaxBundleBytes = 32u * 1024u * 1024u;

            struct Item {
                std::string modId;
                std::string id;
                std::string label;
                std::string hint;
                std::string scope;
            };

            struct PendingEmit {
                std::string modId;
                std::string action;
                std::string dataJson;
            };

            std::vector<Item> sItems;
            std::map<std::string, std::string, std::less<> > sStates;
            std::vector<std::string> sPendingShows;
            std::vector<UiEvent> sPendingToasts;
            std::vector<std::string> sPopups;
            std::string sCurrentPanel;

            std::vector<std::pair<int, UiEventSink> > sSinks;
            int sNextSinkToken = 1;
            bool sUiReady = false;

            std::vector<PendingEmit> sEmits;
            std::vector<std::string> sDirtyStates;

            const std::string &emptyState() {
                static const std::string empty = "{}";
                return empty;
            }

            std::string uiIdOf(std::string_view modId, std::string_view id) {
                std::string uiId;
                uiId.reserve(modId.size() + id.size() + 1);
                uiId.append(modId).push_back(':');
                uiId.append(id);
                return uiId;
            }

            std::optional<fs::path> findBundle(std::string_view modId, bool popup) {
                if (!validModId(modId))
                    return std::nullopt;
                const auto record = registry::find(modId);
                fs::path dir;
                if (record && !record->dir.empty()) {
                    dir = record->dir;
                } else {
                    dir = host().modsRoot() / modId;
                }
                fs::path bundle = dir / "creact" / (popup ? "popup.bundle.js" : "panel.bundle.js");
                std::error_code ec;
                if (!fs::is_regular_file(bundle, ec))
                    return std::nullopt;
                return bundle;
            }

            bool deliverable() {
                return sUiReady && !sSinks.empty();
            }

            void send(const UiEvent &event) {
                const auto sinks = sSinks;
                for (const auto &[token, sink]: sinks) {
                    if (sink)
                        sink(event);
                }
            }

            void broadcast(UiEventType type, std::string_view modId) {
                if (!deliverable())
                    return;
                UiEvent event;
                event.type = type;
                event.modId = modId;
                if (type == UiEventType::State) {
                    const auto it = sStates.find(modId);
                    event.stateJson = it != sStates.end() ? it->second : emptyState();
                }
                send(event);
            }

            void eraseValue(std::vector<std::string> &values, std::string_view value) {
                std::erase_if(values, [value](const std::string &entry) { return entry == value; });
            }

            bool contains(const std::vector<std::string> &values, std::string_view value) {
                return std::find(values.begin(), values.end(), value) != values.end();
            }

            bool stateVisible(std::string_view modId) {
                return !modId.empty() && (sCurrentPanel == modId || contains(sPopups, modId));
            }

            void flushDirtyStates() {
                std::vector<std::string> dirty;
                dirty.swap(sDirtyStates);
                for (const std::string &modId: dirty) {
                    if (stateVisible(modId))
                        broadcast(UiEventType::State, modId);
                }
            }

            void queueEmit(std::string_view modId, std::string_view action, std::string dataJson) {
                if (sEmits.size() >= kMaxQueuedEmits) {
                    LOG_WARN("mod-ui: dropping emit {}:{}, {} emits are already queued", modId, action, sEmits.size());
                    return;
                }
                sEmits.push_back(PendingEmit{std::string(modId), std::string(action), std::move(dataJson)});
            }
        }

        ShowResult showPanel(std::string_view modId) {
            if (!findBundle(modId, false))
                return ShowResult::NoBundle;
            if (!deliverable()) {
                eraseValue(sPendingShows, modId);
                sPendingShows.emplace_back(modId);
                return ShowResult::Queued;
            }
            sCurrentPanel = modId;
            broadcast(UiEventType::Show, modId);
            broadcast(UiEventType::State, modId);
            return ShowResult::Shown;
        }

        bool hidePanel(std::string_view modId) {
            bool hadPending = false;
            if (modId.empty()) {
                hadPending = !sPendingShows.empty();
                sPendingShows.clear();
            } else {
                hadPending = contains(sPendingShows, modId);
                eraseValue(sPendingShows, modId);
            }
            if (sCurrentPanel.empty() || (!modId.empty() && sCurrentPanel != modId))
                return hadPending;
            sCurrentPanel.clear();
            broadcast(UiEventType::Hide, {});
            return true;
        }

        ShowResult showPopup(std::string_view modId) {
            if (!findBundle(modId, true))
                return ShowResult::NoBundle;
            if (!contains(sPopups, modId))
                sPopups.emplace_back(modId);
            if (!deliverable())
                return ShowResult::Queued;
            broadcast(UiEventType::PopupShow, modId);
            broadcast(UiEventType::State, modId);
            return ShowResult::Shown;
        }

        bool hidePopup(std::string_view modId) {
            if (!contains(sPopups, modId))
                return false;
            eraseValue(sPopups, modId);
            broadcast(UiEventType::PopupHide, modId);
            return true;
        }

        bool panelShown(std::string_view modId) {
            return !modId.empty() && (sCurrentPanel == modId || contains(sPendingShows, modId));
        }

        bool popupShown(std::string_view modId) {
            return contains(sPopups, modId);
        }

        void showToast(std::string_view modId, std::string_view title, std::string_view detail, std::string_view tone) {
            UiEvent event;
            event.type = UiEventType::Toast;
            event.modId = modId;
            event.title = title;
            event.detail = detail;
            event.tone = tone;
            if (deliverable()) {
                send(event);
                return;
            }
            if (sPendingToasts.size() < kMaxPendingToasts)
                sPendingToasts.push_back(std::move(event));
        }

        void setState(std::string_view modId, std::string_view json) {
            if (modId.empty())
                return;
            const auto it = sStates.find(modId);
            if (it != sStates.end())
                it->second.assign(json);
            else
                sStates.emplace(std::string(modId), std::string(json));
            if (deliverable() && stateVisible(modId) && !contains(sDirtyStates, modId))
                sDirtyStates.emplace_back(modId);
        }

        const std::string *findState(std::string_view modId) {
            const auto it = sStates.find(modId);
            return it != sStates.end() ? &it->second : nullptr;
        }

        ItemResult registerItem(std::string_view modId, std::string_view id, std::string_view label,
                                std::string_view hint, std::string_view scope) {
            for (Item &item: sItems) {
                if (item.modId == modId && item.id == id) {
                    item.label.assign(label);
                    item.hint.assign(hint);
                    item.scope.assign(scope);
                    return ItemResult::Replaced;
                }
            }
            const auto owned = std::count_if(sItems.begin(), sItems.end(),
                                             [modId](const Item &item) { return item.modId == modId; });
            if (static_cast<std::size_t>(owned) >= kMaxItemsPerMod)
                return ItemResult::LimitReached;
            sItems.push_back(
                Item{
                    std::string(modId), std::string(id), std::string(label), std::string(hint), std::string(scope)
                });
            return ItemResult::Added;
        }

        bool unregisterItem(std::string_view modId, std::string_view id) {
            return std::erase_if(sItems, [modId, id](const Item &item) {
                return item.modId == modId && item.id == id;
            }) > 0;
        }

        void unregisterItems(std::string_view modId) {
            std::erase_if(sItems, [modId](const Item &item) { return item.modId == modId; });
        }

        void registerModules() {
            petrichor::luau_register_module("Courage.UI", openCourageUi);
            petrichor::luau_register_module("Courage.Settings", openCourageSettings);
            addReleaseHandler(&releaseMod);
        }

        bool validModId(std::string_view modId) {
            return !modId.empty() && modId.find(':') == std::string_view::npos;
        }

        void deliverQueued() {
            flushDirtyStates();
            std::vector<PendingEmit> emits;
            emits.swap(sEmits);
            for (const PendingEmit &emit: emits) {
                const auto record = registry::find(emit.modId);
                if (!record || !record->loaded || !record->info.enabled) {
                    LOG_WARN("mod-ui: dropping emit {}:{}, the mod is not loaded", emit.modId, emit.action);
                    continue;
                }
                const std::string event = emit.modId + ":" + emit.action;
                petrichor::luau_fire_event(event.c_str(), emit.dataJson.empty() ? nullptr : emit.dataJson.c_str());
            }
        }

        void releaseMod(std::string_view modId) {
            if (modId.empty())
                return;
            if (const auto it = sStates.find(modId); it != sStates.end())
                sStates.erase(it);
            unregisterItems(modId);
            eraseValue(sPendingShows, modId);
            std::erase_if(sPendingToasts, [modId](const UiEvent &event) { return event.modId == modId; });
            hidePopup(modId);
            if (sCurrentPanel == modId)
                hidePanel(modId);
            eraseValue(sDirtyStates, modId);
            std::erase_if(sEmits, [modId](const PendingEmit &emit) { return emit.modId == modId; });
        }

        void reset() {
            sItems.clear();
            sStates.clear();
            sPendingShows.clear();
            sPendingToasts.clear();
            sPopups.clear();
            sCurrentPanel.clear();
            sDirtyStates.clear();
            sEmits.clear();
        }
    }

    std::vector<ModUiPanel> uiPanels() {
        std::vector<ModUiPanel> panels;
        for (const registry::Record &record: registry::snapshot()) {
            const std::string &title = record.info.name.empty() ? record.info.id : record.info.name;
            if (modui::findBundle(record.info.id, false))
                panels.push_back(ModUiPanel{record.info.id, title, false});
            if (modui::findBundle(record.info.id, true))
                panels.push_back(ModUiPanel{record.info.id, title, true});
        }
        return panels;
    }

    std::vector<ModUiItem> uiItems() {
        std::vector<ModUiItem> items;
        items.reserve(modui::sItems.size());
        for (const modui::Item &item: modui::sItems)
            items.push_back(ModUiItem{
                modui::uiIdOf(item.modId, item.id), item.modId, item.label, item.hint, item.scope
            });
        return items;
    }

    bool uiReadBundle(std::string_view modId, bool popup, std::string &out) {
        const auto bundle = modui::findBundle(modId, popup);
        if (!bundle)
            return false;
        std::error_code ec;
        const std::uintmax_t size = fs::file_size(*bundle, ec);
        if (ec || size > modui::kMaxBundleBytes) {
            LOG_WARN("mod-ui: {} bundle of {} is unreadable or larger than {} bytes", popup ? "popup" : "panel", modId,
                     modui::kMaxBundleBytes);
            return false;
        }
        std::ifstream file(*bundle, std::ios::binary);
        if (!file)
            return false;
        out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        return !file.bad();
    }

    std::string uiStateJson(std::string_view modId) {
        const std::string *state = modui::findState(modId);
        return state ? *state : modui::emptyState();
    }

    std::vector<std::string> uiTakePendingShows() {
        if (modui::sSinks.empty())
            return {};
        modui::sUiReady = true;
        std::vector<std::string> shows;
        shows.swap(modui::sPendingShows);
        if (!shows.empty())
            modui::sCurrentPanel = shows.back();
        for (const std::string &modId: modui::sPopups) {
            modui::broadcast(UiEventType::PopupShow, modId);
            modui::broadcast(UiEventType::State, modId);
        }
        std::vector<UiEvent> toasts;
        toasts.swap(modui::sPendingToasts);
        for (const UiEvent &toast: toasts)
            modui::send(toast);
        return shows;
    }

    void uiShow(std::string_view modId) {
        if (modui::showPanel(modId) == modui::ShowResult::NoBundle)
            LOG_WARN("mod-ui: {} has no panel bundle or is not loaded", modId);
    }

    void uiHide() {
        modui::hidePanel({});
    }

    void uiShowPopup(std::string_view modId) {
        if (modui::showPopup(modId) == modui::ShowResult::NoBundle)
            LOG_WARN("mod-ui: {} has no popup bundle or is not loaded", modId);
    }

    void uiHidePopup(std::string_view modId) {
        modui::hidePopup(modId);
    }

    bool uiHasActivePopups() {
        return !modui::sPopups.empty();
    }

    std::string uiActivePanel() {
        return modui::sCurrentPanel;
    }

    std::vector<std::string> uiActivePopups() {
        return modui::sPopups;
    }

    void uiEmit(std::string_view modId, std::string_view action, std::string dataJson) {
        if (action.empty())
            return;
        if (!modui::validModId(modId)) {
            LOG_WARN(
                "mod-ui: dropping emit {} for mod '{}', mod ids used by the UI must be non-empty and contain no ':'",
                action, modId);
            return;
        }
        modui::queueEmit(modId, action, std::move(dataJson));
    }

    void uiSelectItem(std::string_view id) {
        for (const modui::Item &item: modui::sItems) {
            if (modui::uiIdOf(item.modId, item.id) == id) {
                modui::queueEmit(item.modId, "item/" + item.id, {});
                return;
            }
        }
        LOG_WARN("mod-ui: unknown item {}", id);
    }

    int subscribeUiEvents(UiEventSink sink) {
        const int token = modui::sNextSinkToken++;
        modui::sSinks.emplace_back(token, std::move(sink));
        return token;
    }

    void unsubscribeUiEvents(int token) {
        std::erase_if(modui::sSinks, [token](const auto &entry) { return entry.first == token; });
        if (modui::sSinks.empty())
            modui::sUiReady = false;
    }
}
