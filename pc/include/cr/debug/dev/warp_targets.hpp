#pragma once

namespace cr::dev::warptargets {

struct Stage {
    const char* id;
    const char* name;
};

const Stage* Stages(int* countOut);
const char* StageName(const char* stageId);
const char* RoomName(const char* stage, int room);
const char* LayerName(const char* stage, int room, int layer);
int DefaultSpawn(const char* stage, int room);
int ForcedLayer(const char* stage, int room);

struct LayerInfo {
    int layerNo;
    int spawns[64];
    int spawnCount;
};

struct RoomInfo {
    int roomNo;
    LayerInfo layers[15];
    int layerCount;
};

struct ScanResult {
    char stageId[16];
    RoomInfo rooms[64];
    int roomCount;
    bool valid;
};

const ScanResult* Scan(const char* stageId);
const ScanResult* Rescan(const char* stageId);

struct Resolved {
    int room;
    int spawn;
    int layer;
    bool ok;
};

Resolved ResolveWarp(const char* stage, int room, int spawn, int layer);

}
