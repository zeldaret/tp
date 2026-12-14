#include "cr/ui/bridge/module.hpp"

#include "cr/ui/creact_backend.hpp"

namespace cr::ui::bridge {
    namespace {
        class DisplayValues final : public Module {
        public:
            DisplayValues() {
                answer("display/metrics", &DisplayValues::metrics);
            }

        private:
            static Json metrics(const Json &) {
                return {{"contentScale", readDisplayContentScale()}};
            }
        };

        CR_BRIDGE_MODULE(DisplayValues)
    } // namespace
} // namespace cr::ui::bridge
