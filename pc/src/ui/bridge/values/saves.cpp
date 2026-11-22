#include "cr/ui/bridge/module.hpp"

#include "cr/ui/saves.hpp"

namespace cr::ui::bridge {
    namespace {
        class SaveValues final : public Module {
        public:
            SaveValues() {
                answer("saves/list", &SaveValues::list);
                saves::rescan();
            }

            void tick(float) override {
                if (saves::finishScan())
                    emit({{"type", "saves/changed"}, {"files", Json::parse(saves::listJson())}});
            }

        private:
            static Json list(const Json &) {
                return Json::parse(saves::listJson());
            }
        };

        CR_BRIDGE_MODULE(SaveValues)
    } // namespace
} // namespace cr::ui::bridge
