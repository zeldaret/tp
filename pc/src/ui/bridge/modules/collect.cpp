#include "cr/ui/bridge/module.hpp"

#include "cr/ui/collect_model.hpp"
#include "cr/ui/session.hpp"

namespace cr::ui::bridge {
    namespace {
        class Collect final : public Module {
        public:
            Collect() {
                on("collect/show", &Collect::show);
                on("collect/hide", &Collect::hide);
            }

        private:
            static void show(const Json &message) {
                if (phase() != Phase::Boot)
                    return;

                collectModel::Selection selection;
                if (message.value("model", "fusedShadow") == "mirror")
                    selection.kind = collectModel::Kind::Mirror;
                selection.pieces = message.value("pieces", 4);
                collectModel::show(selection);
            }

            static void hide(const Json &) {
                collectModel::hide();
            }
        };

        CR_BRIDGE_MODULE(Collect)
    }
}
