#include "cr/ui/bridge/module.hpp"

#include "cr/freecam/freecam.hpp"
#include "cr/ui/session.hpp"

namespace cr::ui::bridge {
    namespace {
        class Freecam final : public Module {
        public:
            Freecam() {
                on("freecam/set", &Freecam::set);
                on("freecam/toggle", &Freecam::toggle);
                on("freecam/menu", &Freecam::menu);
            }

        private:
            static void toggle(const Json &) {
                if (phase() == Phase::Game)
                    freecam::setEnabled(!freecam::active());
            }

            static void menu(const Json &) {
                if (phase() == Phase::Game)
                    freecam::requestMenu();
            }

            static void set(const Json &message) {
                if (phase() == Phase::Game)
                    freecam::setEnabled(message.value("enabled", false));
            }
        };

        CR_BRIDGE_MODULE(Freecam)
    } // namespace
} // namespace cr::ui::bridge
