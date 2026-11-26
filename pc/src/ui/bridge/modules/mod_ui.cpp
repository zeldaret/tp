#include "cr/ui/bridge/module.hpp"

#include "cr/mod/runtime.hpp"

#include <mutex>
#include <string>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        class ModUi final : public Module {
        public:
            ModUi() {
                answer("modui/popup/active", &ModUi::activePopups);
                answer("modui/popup/bundle", &ModUi::popupBundle);
                answer("modui/state", &ModUi::getState);
                on("modui/emit", &ModUi::onEmit);

                token_ = mod::subscribeUiEvents([this](const mod::UiEvent &event) {
                    onUiEvent(event);
                });

                mod::uiTakePendingShows();
            }

            ~ModUi() override {
                if (token_) {
                    mod::unsubscribeUiEvents(token_);
                    token_ = 0;
                }
            }

            void tick(float) override {
                std::vector<Json> queued;
                {
                    std::lock_guard lock(mutex_);
                    queued.swap(pendingEvents_);
                }
                for (const auto &ev : queued) {
                    emit(ev);
                }
            }

        private:
            void onUiEvent(const mod::UiEvent &event) {
                std::lock_guard lock(mutex_);
                switch (event.type) {
                    case mod::UiEventType::PopupShow:
                        pendingEvents_.push_back({
                            {"type", "modui/popup/show"},
                            {"modId", event.modId}
                        });
                        break;
                    case mod::UiEventType::PopupHide:
                        pendingEvents_.push_back({
                            {"type", "modui/popup/hide"},
                            {"modId", event.modId}
                        });
                        break;
                    case mod::UiEventType::State:
                        pendingEvents_.push_back({
                            {"type", "modui/state"},
                            {"modId", event.modId},
                            {"state", event.stateJson.empty() ? "{}" : event.stateJson}
                        });
                        break;
                    default:
                        break;
                }
            }

            static Json activePopups(const Json &) {
                return {{"popups", mod::uiActivePopups()}};
            }

            static Json getState(const Json &req) {
                const std::string modId = req.value("modId", "");
                return {{"state", mod::uiStateJson(modId)}};
            }

            static Json popupBundle(const Json &req) {
                const std::string modId = req.value("modId", "");
                std::string bundle;
                if (!mod::uiReadBundle(modId, true, bundle)) {
                    return {{"ok", false}, {"bundle", ""}};
                }
                return {{"ok", true}, {"bundle", bundle}};
            }

            static void onEmit(const Json &msg) {
                const std::string modId = msg.value("modId", "");
                const std::string action = msg.value("action", "");
                std::string dataJson = "{}";
                if (msg.contains("data")) {
                    if (msg["data"].is_string()) {
                        dataJson = msg["data"].get<std::string>();
                    } else {
                        dataJson = msg["data"].dump();
                    }
                }
                mod::uiEmit(modId, action, std::move(dataJson));
            }

            int token_ = 0;
            std::mutex mutex_;
            std::vector<Json> pendingEvents_;
        };

        CR_BRIDGE_MODULE(ModUi)
    }
}
