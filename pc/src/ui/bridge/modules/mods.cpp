#include "cr/ui/bridge/module.hpp"

#include "cr/mod/runtime.hpp"

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        const char *kindName(mod::Kind kind) {
            switch (kind) {
                case mod::Kind::Asset:
                    return "asset";
                case mod::Kind::Mixed:
                    return "mixed";
                case mod::Kind::Code:
                    return "code";
            }
            return "code";
        }

        std::vector<mod::ModInfo> modsInOrder() {
            std::vector<mod::ModInfo> mods = mod::listMods();
            std::stable_sort(mods.begin(), mods.end(), [](const mod::ModInfo &left, const mod::ModInfo &right) {
                return left.loadOrder < right.loadOrder;
            });
            return mods;
        }

        std::unordered_set<std::string> panelModIds() {
            std::unordered_set<std::string> ids;
            for (const mod::ModUiPanel &panel: mod::uiPanels()) {
                if (!panel.popup)
                    ids.insert(panel.modId);
            }
            return ids;
        }

        Json modList() {
            const auto panels = panelModIds();
            Json list = Json::array();
            for (const mod::ModInfo &info: modsInOrder()) {
                list.push_back({
                    {"id", info.id},
                    {"name", info.name},
                    {"author", info.author},
                    {"version", info.version},
                    {"kind", kindName(info.kind)},
                    {"enabled", info.enabled},
                    {"description", info.description},
                    {"rootPath", info.rootPath},
                    {"error", info.error},
                    {"needsRestart", info.needsRestart},
                    {"hasPanel", panels.contains(info.id)},
                });
            }
            return list;
        }

        class Mods final : public Module {
        public:
            Mods() {
                answer("mods/list", &Mods::list);
                on("mod/enable", &Mods::enable);
                on("mod/move", &Mods::move);
                on("mods/rescan", &Mods::rescan);
                subscription_ = mod::subscribeChanged([this] { changed_ = true; });
            }

            ~Mods() override {
                mod::unsubscribeChanged(subscription_);
            }

            void tick(float) override {
                if (!changed_)
                    return;

                changed_ = false;
                emit({{"type", "mods/changed"}, {"mods", modList()}});
            }

        private:
            static Json list(const Json &) {
                return modList();
            }

            static void enable(const Json &message) {
                mod::requestSetEnabled(message.value("id", ""), message.value("enabled", true));
            }

            static void rescan(const Json &) {
                mod::requestReload();
            }

            static void move(const Json &message) {
                const std::string id = message.value("id", "");
                std::vector<std::string> order;
                for (const mod::ModInfo &info: modsInOrder())
                    order.push_back(info.id);

                const auto current = std::find(order.begin(), order.end(), id);
                if (current == order.end())
                    return;

                order.erase(current);
                const int target = std::clamp(message.value("index", 0), 0, static_cast<int>(order.size()));
                order.insert(order.begin() + target, id);
                mod::requestSetLoadOrder(std::move(order));
            }

            int subscription_ = 0;
            bool changed_ = false;
        };

        CR_BRIDGE_MODULE(Mods)
    }
}
