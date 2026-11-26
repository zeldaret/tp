#include "cr/ui/bridge/module.hpp"

#include "cr/ui/saves.hpp"

namespace cr::ui::bridge {
    namespace {
        class Save final : public Module {
        public:
            Save() {
                on("save/delete", &Save::remove);
            }

        private:
            void remove(const Json &message) {
                if (saves::deleteFile(message.value("file", "")))
                    saves::rescan();
            }
        };

        CR_BRIDGE_MODULE(Save)
    } // namespace
} // namespace cr::ui::bridge
