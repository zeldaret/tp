#pragma once

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

struct DevMapRoomWarp {
    char stage[16];
    int room;
    int spawn;
    int layer;
};

namespace cr::dev::map {

void scanStage(const char* stageId);
bool resolveRoomWarp(const char* stageId, int roomNo, DevMapRoomWarp* out);
void executeWarp(const DevMapRoomWarp* warp);
int buildRoomWarpList(const char* const* stages, int stageCount, DevMapRoomWarp* out,
                      int maxOut);
void drawSceneChangerPanel(void);
void drawSceneChangerMenuItem(void);

}

#endif
