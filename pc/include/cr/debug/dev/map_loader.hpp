#pragma once

#include <vector>
#include <string>

struct DevMapRoomWarp {
    char stage[16];
    int room;
    int spawn;
    int layer;
};

namespace cr::dev::map {

struct CurrentWarpState {
    std::string stage;
    std::string friendlyStage;
    int startRoom = 0;
    int startSpawn = 0;
    int startLayer = 0;
    int liveRoom = -1;
};

struct StageItem {
    std::string id;
    std::string name;
    std::string category;
};

struct RoomLayerItem {
    int layerNo = 0;
    std::string name;
    bool isBuggy = false;
    std::vector<int> spawns;
};

struct RoomItem {
    int roomNo = 0;
    std::string name;
    int defaultSpawn = 0;
    int forcedLayer = -1;
    bool isBuggy = false;
    std::vector<RoomLayerItem> layers;
};

struct StageScanData {
    std::string stageId;
    bool valid = false;
    std::vector<RoomItem> rooms;
};

CurrentWarpState getCurrentState();
std::vector<StageItem> getStages();
StageScanData getStageScan(const char* stageId, bool forceRescan = false);
bool resolveRoomWarp(const char* stageId, int roomNo, DevMapRoomWarp* out);
void executeWarp(const char* stage, int room, int spawn, int layer);
void executeWarp(const DevMapRoomWarp* warp);
int buildRoomWarpList(const char* const* stages, int stageCount, DevMapRoomWarp* out, int maxOut);

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
void drawSceneChangerPanel(void);
void drawSceneChangerMenuItem(void);
#endif

} // namespace cr::dev::map
