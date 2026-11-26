#include "cr/ui/bridge/module.hpp"

#include "cr/debug/dev/cutscene_targets.hpp"
#include "cr/debug/dev/map_loader.hpp"
#include "cr/debug/dev/warp_targets.hpp"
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
                answer("map/cutscenes", &MapLoader::cutscenes);
                on("map/warp", &MapLoader::warp);
                on("map/cutscene", &MapLoader::playCutscene);
            }

        private:
            static Json state(const Json &) {
                const auto current = cr::dev::map::getCurrentState();
                return {
                    {"stage", current.stage},
                    {"friendlyStage", current.friendlyStage},
                    {"startRoom", current.startRoom},
                    {"startSpawn", current.startSpawn},
                    {"startLayer", current.startLayer},
                    {"liveRoom", current.liveRoom},
                };
            }

            static Json stages(const Json &) {
                Json list = Json::array();
                for (const auto &stage : cr::dev::map::getStages()) {
                    list.push_back({
                        {"id", stage.id},
                        {"name", stage.name},
                        {"category", stage.category},
                    });
                }
                return list;
            }

            static Json scan(const Json &message) {
                const std::string stageId = message.value("stage", "");
                const auto result = cr::dev::map::getStageScan(stageId.c_str());

                Json rooms = Json::array();
                for (const auto &room : result.rooms) {
                    Json layers = Json::array();
                    for (const auto &layer : room.layers) {
                        layers.push_back({
                            {"layerNo", layer.layerNo},
                            {"name", layer.name},
                            {"isBuggy", layer.isBuggy},
                            {"spawns", layer.spawns},
                        });
                    }
                    rooms.push_back({
                        {"roomNo", room.roomNo},
                        {"name", room.name},
                        {"defaultSpawn", room.defaultSpawn},
                        {"forcedLayer", room.forcedLayer},
                        {"isBuggy", room.isBuggy},
                        {"layers", std::move(layers)},
                    });
                }

                return {
                    {"stageId", result.stageId},
                    {"valid", result.valid},
                    {"rooms", std::move(rooms)},
                };
            }

            static Json cutscenes(const Json &) {
                int count = 0;
                const auto *table = cr::dev::cutscenetargets::Cutscenes(&count);

                Json list = Json::array();
                for (int index = 0; index < count; index++) {
                    const auto &cutscene = table[index];
                    if (cutscene.disabled) continue;

                    const char *stageName = cr::dev::warptargets::StageName(cutscene.stage);
                    const char *roomName = cr::dev::warptargets::RoomName(cutscene.stage, cutscene.room);
                    list.push_back({
                        {"event", cutscene.event},
                        {"label", cutscene.label[0] ? cutscene.label : cutscene.event},
                        {"stage", cutscene.stage},
                        {"stageName", stageName ? stageName : cutscene.stage},
                        {"room", cutscene.room},
                        {"roomName", roomName ? roomName : "Room " + std::to_string(cutscene.room)},
                    });
                }
                return list;
            }

            static void playCutscene(const Json &message) {
                const std::string event = message.value("event", "");
                const std::string stage = message.value("stage", "");
                const auto *cutscene = cr::dev::cutscenetargets::FindCutscene(event.c_str(), stage.c_str());
                if (!cutscene || cutscene->disabled) return;

                LOG_INFO("Playing cutscene via Creact Map Loader: {} {}", cutscene->event, cutscene->stage);
                cr::dev::cutscenetargets::Play(*cutscene);
                overlay().closeMenu();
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
        };

        CR_BRIDGE_MODULE(MapLoader)
    } // namespace
} // namespace cr::ui::bridge
