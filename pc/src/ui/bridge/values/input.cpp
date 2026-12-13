#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/ui/overlay.hpp"

#if PLATFORM_ANDROID
#include "cr/input/touch/touch_overlay_android.hpp"
#endif

#include <rainfall/input/gamepad.h>

#include <algorithm>
#include <string>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        constexpr float kControllerToastSeconds = 2.8f;

        const char *bindingName(int action, int slot) {
            const char *name = InputConfig::getBindingDisplayName(Config::input.bindings[action][slot]);
            return name ? name : "";
        }

        class InputValues final : public Module {
        public:
            InputValues() {
                answer("input/bindings", &InputValues::bindings);
                answer("input/controller", &InputValues::controller);
            }

#if PLATFORM_ANDROID
            void tick(float) override {
                std::vector<std::string> pads;
                for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
                    if (cr::input::touch::android::IsPhysicalGamepad(device)) {
                        pads.emplace_back(rainfall::input::gamepadGetName(device));
                    }
                }

                std::vector<std::string> known = knownPads_;
                for (const std::string &name : pads) {
                    const auto match = std::find(known.begin(), known.end(), name);
                    if (match != known.end()) {
                        known.erase(match);
                        continue;
                    }
                    overlay().holdOpen(kControllerToastSeconds);
                    emit({{"type", "input/controller-connected"}, {"name", name}});
                }
                knownPads_ = std::move(pads);
            }
#endif

        private:
            static Json bindings(const Json &) {
                Json list = Json::array();
                for (int action = 0; action < GC_ACTION_COUNT; ++action) {
                    list.push_back({
                        {"action", action},
                        {"label", InputConfig::getActionName(action)},
                        {"keyboard", bindingName(action, 0)},
                        {"gamepad", bindingName(action, 1)},
                    });
                }
                return list;
            }

            static Json controller(const Json &) {
                for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
                    if (rainfall::input::gamepadIsConnected(device)) {
                        const char *name = rainfall::input::gamepadGetName(device);
                        return {{"connected", true}, {"name", name ? name : ""}};
                    }
                }
                return {{"connected", false}, {"name", ""}};
            }

#if PLATFORM_ANDROID
            std::vector<std::string> knownPads_;
#endif
        };

        CR_BRIDGE_MODULE(InputValues)
    } // namespace
} // namespace cr::ui::bridge
