#include "cr/ui/bridge/module.hpp"

#include "cr/ui/screenshots.hpp"

namespace cr::ui::bridge {
    namespace {
        class Screenshot final : public Module {
        public:
            Screenshot() {
                on("screenshot/delete", &Screenshot::remove);
                on("screenshot/menu", &Screenshot::setInMenu);
            }

        private:
            static void remove(const Json &message) {
                screenshots::remove(message.value("file", ""));
            }

            static void setInMenu(const Json &message) {
                screenshots::setInMenu(message.value("file", ""), message.value("inMenu", true));
            }
        };

        CR_BRIDGE_MODULE(Screenshot)
    } // namespace
} // namespace cr::ui::bridge
