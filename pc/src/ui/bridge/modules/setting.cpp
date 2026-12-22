#include "cr/ui/bridge/module.hpp"
#include "cr/ui/bridge/settings_json.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <optional>

namespace cr::ui::bridge {
    namespace {
        constexpr float kRebindGuardSeconds = 10.0f / 30.0f;
        constexpr float kRebindTimeoutSeconds = 290.0f / 30.0f;

        std::optional<settings::Value> settingFromJson(const Json &json) {
            if (json.is_boolean())
                return json.get<bool>();
            if (json.is_number_integer())
                return json.get<int>();
            if (json.is_number())
                return json.get<float>();
            if (json.is_string())
                return json.get<std::string>();
            return std::nullopt;
        }

        class Setting final : public Module {
        public:
            Setting() {
                on("setting/set", &Setting::set);
                on("setting/rebind", &Setting::rebind);
                on("setting/rebind-cancel", &Setting::rebindCancel);

                subscription_ = settings::subscribe([this](const settings::Entry &entry) { changed(entry); });
            }

            ~Setting() override {
                settings::unsubscribe(subscription_);
            }

            bool capturingInput() const override {
                return rebind_.active;
            }

            void cancelCapture() override {
                finishRebind("cancelled");
            }

            void tick(float dt) override {
                if (!rebind_.active)
                    return;

                rainfall::input::Binding captured = rainfall::input::bindingNone();
                if (rebind_.guardSeconds > 0.0f) {
                    rebind_.guardSeconds -= dt;
                    input::PollBindingCapture(true, true, captured);
                    return;
                }

                if (input::PollBindingCapture(rebind_.keyboard, rebind_.gamepad, captured)) {
                    Config::input.applyRebind(rebind_.action, rebind_.slot, captured);
                    Config::WriteConfig();
                    emitBindings();
                    finishRebind("captured", bindingName(rebind_.action, rebind_.slot));
                    return;
                }

                rebind_.remainingSeconds -= dt;
                if (rebind_.remainingSeconds <= 0.0f)
                    finishRebind("timeout");
            }

        private:
            struct Rebind {
                bool active = false;
                int action = 0;
                int slot = 0;
                bool keyboard = true;
                bool gamepad = true;
                float guardSeconds = 0.0f;
                float remainingSeconds = 0.0f;
            };

            static void set(const Json &message) {
                const std::string id = message.value("id", "");
                const settings::Entry *entry = settings::find(id);
                if (!entry) {
                    LOG_WARN("setting/set: unknown id {}", id);
                    return;
                }

                const std::optional<settings::Value> value = settingFromJson(message.value("value", Json()));
                if (!value) {
                    LOG_WARN("setting/set: unsupported value for {}", id);
                    return;
                }

                settings::set(*entry, *value);
                settings::save();
            }

            void rebind(const Json &message) {
                const int action = message.value("action", -1);
                const int slot = message.value("slot", -1);
                if (action < 0 || action >= GC_ACTION_COUNT || slot < 0 || slot > 1)
                    return;

                finishRebind("cancelled");

                const std::string source = message.value("source", "");
                rebind_ = {
                    .active = true,
                    .action = action,
                    .slot = slot,
                    .keyboard = source != "gamepad",
                    .gamepad = source != "keyboard",
                    .guardSeconds = kRebindGuardSeconds,
                    .remainingSeconds = kRebindTimeoutSeconds,
                };
            }

            void rebindCancel(const Json &) {
                finishRebind("cancelled");
            }

            void finishRebind(const char *status, const char *displayName = nullptr) {
                if (!rebind_.active)
                    return;

                Json event = {
                    {"type", "setting/rebind-result"},
                    {"status", status},
                    {"action", rebind_.action},
                    {"slot", rebind_.slot},
                };
                if (displayName)
                    event["displayName"] = displayName;

                rebind_ = {};
                emit(event);
            }

            void emitBindings() const {
                for (int action = 0; action < GC_ACTION_COUNT; action++) {
                    for (int slot = 0; slot < 2; slot++) {
                        emit({
                            {"type", "setting/changed"},
                            {"id", bindingSettingId(action, slot)},
                            {"value", bindingName(action, slot)},
                        });
                    }
                }
            }

            void changed(const settings::Entry &entry) {
                emit({
                    {"type", "setting/changed"},
                    {"id", entry.id},
                    {"value", settingToJson(settings::get(entry))},
                });
            }

            int subscription_ = 0;
            Rebind rebind_;
        };

        CR_BRIDGE_MODULE(Setting)
    } // namespace
} // namespace cr::ui::bridge
