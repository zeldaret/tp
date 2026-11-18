#include "cr/ui/bridge/module.hpp"

#include "cr/debug/dev/map_loader.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

namespace cr::ui::bridge {
    namespace {
        class MapLoader final : public Module {
        public:
            MapLoader() {
                answer("map/state", &MapLoader::state);
                answer("map/stages", &MapLoader::stages);
                answer("map/scan", &MapLoader::scan);
                on("map/warp", &MapLoader::warp);
                on("map/rescan", &MapLoader::rescan);
            }

        private:
            static Json state(const Json &) {
                const auto cur = cr::dev::map::getCurrentState();
                return {
                    {"stage", cur.stage},
                    {"friendlyStage", cur.friendlyStage},
                    {"startRoom", cur.startRoom},
                    {"startSpawn", cur.startSpawn},
                    {"startLayer", cur.startLayer},
                    {"liveRoom", cur.liveRoom},
                };
            }

            static Json stages(const Json &) {
                const auto list = cr::dev::map::getStages();
                Json arr = Json::array();
                for (const auto &item : list) {
                    arr.push_back({
                        {"id", item.id},
                        {"name", item.name},
                        {"category", item.category},
                    });
                }
                return arr;
            }

            static Json scan(const Json &message) {
                const std::string stageId = message.value("stage", "");
                const bool force = message.value("force", false);
                const auto result = cr::dev::map::getStageScan(stageId.c_str(), force);

                Json rooms = Json::array();
                for (const auto &r : result.rooms) {
                    Json layers = Json::array();
                    for (const auto &l : r.layers) {
                        layers.push_back({
                            {"layerNo", l.layerNo},
                            {"name", l.name},
                            {"isBuggy", l.isBuggy},
                            {"spawns", l.spawns},
                        });
                    }
                    rooms.push_back({
                        {"roomNo", r.roomNo},
                        {"name", r.name},
                        {"defaultSpawn", r.defaultSpawn},
                        {"forcedLayer", r.forcedLayer},
                        {"isBuggy", r.isBuggy},
                        {"layers", std::move(layers)},
                    });
                }

                return {
                    {"stageId", result.stageId},
                    {"valid", result.valid},
                    {"rooms", std::move(rooms)},
                };
            }

            static void warp(const Json &message) {
                const std::string stage = message.value("stage", "");
                const int room = message.value("room", 0);
                const int spawn = message.value("spawn", 0);
                const int layer = message.value("layer", -1);

                if (stage.empty()) return;

                LOG_INFO("Warping via Creact Map Loader: {} R{} S{} L{}", stage, room, spawn, layer);
                cr::dev::map::executeWarp(stage.c_str(), room, spawn, layer);
                overlay().closeMenu();
            }

            static void rescan(const Json &message) {
                const std::string stage = message.value("stage", "");
                if (!stage.empty()) {
                    cr::dev::map::getStageScan(stage.c_str(), true);
                }
            }
        };

        CR_BRIDGE_MODULE(MapLoader)
    } // namespace
} // namespace cr::ui::bridge
