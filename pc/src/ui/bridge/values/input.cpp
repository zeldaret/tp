#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"

#include <rainfall/input/gamepad.h>

namespace cr::ui::bridge {
    namespace {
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
        };

        CR_BRIDGE_MODULE(InputValues)
    } // namespace
} // namespace cr::ui::bridge
