#include "cr/ui/bridge/module.hpp"

#include "cr/mod/runtime.hpp"
#include "cr/ui/overlay.hpp"

#include <mutex>
#include <string>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        constexpr float kModToastSeconds = 3.6f;

        class ModUi final : public Module {
        public:
            ModUi() {
                answer("modui/popup/active", &ModUi::activePopups);
                answer("modui/popup/bundle", &ModUi::popupBundle);
                answer("modui/panel/active", &ModUi::activePanel);
                answer("modui/panel/bundle", &ModUi::panelBundle);
                answer("modui/state", &ModUi::getState);
                on("modui/emit", &ModUi::onEmit);
                on("modui/show", &ModUi::onShow);
                on("modui/hide", &ModUi::onHide);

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
                for (const auto &ev: queued) {
                    if (ev.value("type", "") == "modui/toast")
                        overlay().holdOpen(kModToastSeconds);
                    emit(ev);
                }
            }

        private:
            void onUiEvent(const mod::UiEvent &event) {
                std::lock_guard lock(mutex_);
                switch (event.type) {
                    case mod::UiEventType::Show:
                        pendingEvents_.push_back({{"type", "modui/panel/show"}, {"modId", event.modId}});
                        break;
                    case mod::UiEventType::Hide:
                        pendingEvents_.push_back({{"type", "modui/panel/hide"}});
                        break;
                    case mod::UiEventType::PopupShow:
                        pendingEvents_.push_back({{"type", "modui/popup/show"}, {"modId", event.modId}});
                        break;
                    case mod::UiEventType::PopupHide:
                        pendingEvents_.push_back({{"type", "modui/popup/hide"}, {"modId", event.modId}});
                        break;
                    case mod::UiEventType::State:
                        pendingEvents_.push_back({
                            {"type", "modui/state"},
                            {"modId", event.modId},
                            {"state", event.stateJson.empty() ? "{}" : event.stateJson},
                        });
                        break;
                    case mod::UiEventType::Toast:
                        pendingEvents_.push_back({
                            {"type", "modui/toast"},
                            {"modId", event.modId},
                            {"title", event.title},
                            {"detail", event.detail},
                            {"tone", event.tone},
                        });
                        break;
                }
            }

            static Json activePanel(const Json &) {
                return {{"modId", mod::uiActivePanel()}};
            }

            static Json activePopups(const Json &) {
                return {{"popups", mod::uiActivePopups()}};
            }

            static Json getState(const Json &req) {
                return {{"state", mod::uiStateJson(req.value("modId", ""))}};
            }

            static Json readBundle(const Json &req, bool popup) {
                std::string bundle;
                if (!mod::uiReadBundle(req.value("modId", ""), popup, bundle))
                    return {{"ok", false}, {"bundle", ""}};
                return {{"ok", true}, {"bundle", std::move(bundle)}};
            }

            static Json panelBundle(const Json &req) {
                return readBundle(req, false);
            }

            static Json popupBundle(const Json &req) {
                return readBundle(req, true);
            }

            static void onShow(const Json &msg) {
                mod::uiShow(msg.value("modId", ""));
            }

            static void onHide(const Json &) {
                mod::uiHide();
            }

            static void onEmit(const Json &msg) {
                std::string dataJson = "{}";
                if (msg.contains("data")) {
                    if (msg["data"].is_string())
                        dataJson = msg["data"].get<std::string>();
                    else
                        dataJson = msg["data"].dump();
                }
                mod::uiEmit(msg.value("modId", ""), msg.value("action", ""), std::move(dataJson));
            }

            int token_ = 0;
            std::mutex mutex_;
            std::vector<Json> pendingEvents_;
        };

        CR_BRIDGE_MODULE(ModUi)
    }
}
