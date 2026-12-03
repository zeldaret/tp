#include "cr/ui/bridge/module.hpp"

#include "cr/ui/screenshots.hpp"

namespace cr::ui::bridge {
    namespace {
        class ScreenshotValues final : public Module {
        public:
            ScreenshotValues() {
                answer("screenshots/list", &ScreenshotValues::list);
            }

            void tick(float) override {
                const std::uint32_t current = screenshots::revision();
                if (current == seen_)
                    return;

                seen_ = current;
                emit({{"type", "screenshots/changed"}, {"files", list({})}});
            }

        private:
            static Json list(const Json &) {
                Json files = Json::array();
                for (const screenshots::Entry &entry: screenshots::list())
                    files.push_back({{"file", entry.file}, {"timestamp", entry.timestamp}, {"size", entry.size}, {"inMenu", entry.inMenu}});
                return files;
            }

            std::uint32_t seen_ = screenshots::revision();
        };

        CR_BRIDGE_MODULE(ScreenshotValues)
    } // namespace
} // namespace cr::ui::bridge
