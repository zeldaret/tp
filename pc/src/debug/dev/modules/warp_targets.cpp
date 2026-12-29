#include "cr/debug/dev/warp_targets.hpp"
#include "JSystem/JKernel/JKRArchive.h"
#include "d/d_stage.h"
#if PC_MOD
#include "cr/mod/api/stage.hpp"
#include "cr/mod/registry.hpp"
#endif
#include "cr/core/paths.hpp"

#include <stdio.h>
#include <string.h>
#include <filesystem>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

extern "C" const char* DVDGetRoot(void);

namespace cr::dev::warptargets {

namespace {

const Stage s_stages[] = {
    {"D_MN01",  "Lakebed Temple"}, {"D_MN01A", "Lakebed Temple: Morpheel"}, {"D_MN01B", "Lakebed Temple: Deku Toad"},
    {"D_MN04",  "Goron Mines"},    {"D_MN04A", "Goron Mines: Fyrus"},
    {"D_MN04B", "Goron Mines: Dangoro"},
    {"D_MN05",  "Forest Temple"},  {"D_MN05A", "Forest Temple: Diababa"},
    {"D_MN05B", "Forest Temple: Ook"},
    {"D_MN06",  "Temple of Time"}, {"D_MN06A", "Temple of Time: Armogohma"},
    {"D_MN06B", "Temple of Time: Darknut"},
    {"D_MN07",  "City in the Sky"}, {"D_MN07A", "City in the Sky: Argorok"},
    {"D_MN07B", "City in the Sky: Aeralfos"},
    {"D_MN08",  "Palace of Twilight"}, {"D_MN08A", "Palace of Twilight: Throne Room"},
    {"D_MN08B", "Phantom Zant 1"},     {"D_MN08C", "Phantom Zant 2"},
    {"D_MN08D", "Zant Boss Fight"},
    {"D_MN09",  "Hyrule Castle"},      {"D_MN09A", "Ganondorf"},
    {"D_MN09B", "Ganondorf Horse Fight"}, {"D_MN09C", "Ganondorf Final Fight"},
    {"D_MN10",  "Arbiter's Grounds"},  {"D_MN10A", "Stallord"},
    {"D_MN10B", "Death Sword"},
    {"D_MN11",  "Snowpeak Ruins"},     {"D_MN11A", "Blizzeta"},
    {"D_MN11B", "Darkhammer"},         {"D_SB00",  "Ice Block Puzzle"},
    {"D_SB01",  "Cave of Ordeals"},    {"D_SB02",  "Kakariko Gorge Lantern Cave"},
    {"D_SB03",  "Lake Hylia: Lantern Cave"}, {"D_SB04", "Bridge of Eldin Magnet Cave"},
    {"D_SB05",  "Grotto Grass 1"},       {"D_SB06",  "Grotto Grass 2"},
    {"D_SB07",  "Grotto Rock 1"},      {"D_SB08",  "Grotto Rock 2"},
    {"D_SB09",  "Grotto Pond"}, {"D_SB10",  "Faron Woods: Cave"},
    {"F_SP00",  "Ordon Ranch"},        {"F_SP102", "Title Screen/King Bulbin Fight"},
    {"F_SP103", "Ordon Village"},      {"F_SP104", "Ordon Spring"},
    {"F_SP108", "Faron Woods"},        {"F_SP109", "Kakariko Village"},
    {"F_SP110", "Death Mountain"},     {"F_SP111", "Kakariko Graveyard"},
    {"F_SP112", "Zora's River"},       {"F_SP113", "Zora's Domain"},
    {"F_SP114", "Snowpeak"},           {"F_SP115", "Lake Hylia"},
    {"F_SP116", "Hyrule Castle Town"},  {"F_SP117", "Sacred Grove"},
    {"F_SP118", "Arbiter's Grounds Exterior"}, {"F_SP121", "Hyrule Field"},
    {"F_SP122", "Castle Town Gates"}, {"F_SP123", "Great Bridge of Hylia Battle"},
    {"F_SP124", "Gerudo Desert"},
    {"F_SP125", "Mirror Chamber"},     {"F_SP126", "Upper Zora's River"},
    {"F_SP127", "Fishing Hole"},       {"F_SP128", "Hidden Village"},
    {"F_SP200", "Hidden Skill: Ring Field"},
    {"R_SP01",  "Ordon Interiors"},    {"R_SP107", "Hyrule Castle Sewers"},
    {"R_SP108", "Faron Interiors"}, {"R_SP109", "Kakariko Interiors"},
    {"R_SP110", "Death Mountain Interiors"}, {"R_SP116", "Castle Town Interiors"},
    {"R_SP127", "Fishing Hole Interiors"},             {"R_SP128", "Impaz's House"},
    {"R_SP160", "Hyrule Castle Town Shops"},
    {"R_SP161", "STAR Tent"},               {"R_SP209", "Kakariko Sanctuary Basement"},
    {"R_SP300", "Ending"}, {"R_SP301", "Hyrule Castle: Throne Room"},
    {"S_MV000", "Cutscene/Intro"},
};

const size_t kScanCacheMax = 8;

std::vector<std::unique_ptr<ScanResult>> s_scanCache;

ScanResult* findCachedScan(const char* stageId) {
    for (const std::unique_ptr<ScanResult>& s : s_scanCache) {
        if (strcmp(s->stageId, stageId) == 0) return s.get();
    }
    return nullptr;
}

void dropCachedScan(const char* stageId) {
    for (size_t i = 0; i < s_scanCache.size(); i++) {
        if (strcmp(s_scanCache[i]->stageId, stageId) == 0) {
            s_scanCache.erase(s_scanCache.begin() + i);
            return;
        }
    }
}

bool layerHasSpawn(const LayerInfo& layer, int spawn) {
    for (int i = 0; i < layer.spawnCount; i++) {
        if (layer.spawns[i] == spawn) {
            return true;
        }
    }
    return false;
}

void layerAddSpawn(LayerInfo* layer, int spawn) {
    if (!layer || layer->spawnCount >= (int)(sizeof(layer->spawns) / sizeof(layer->spawns[0]))) {
        return;
    }
    if (layerHasSpawn(*layer, spawn)) {
        return;
    }
    layer->spawns[layer->spawnCount++] = spawn;
}

int layerFromTag(char tag) {
    if (tag >= '0' && tag <= '9') return tag - '0';
    if (tag >= 'a' && tag <= 'e') return tag - 'a' + 10;
    if (tag >= 'A' && tag <= 'E') return tag - 'A' + 10;
    return -1;
}

namespace fs = std::filesystem;

constexpr u32 fourcc(const char (&tag)[5]) {
    return ((u32)(u8)tag[0] << 24) | ((u32)(u8)tag[1] << 16) |
           ((u32)(u8)tag[2] << 8) | (u32)(u8)tag[3];
}

constexpr u32 threecc(const char (&tag)[4]) {
    return ((u32)(u8)tag[0] << 16) | ((u32)(u8)tag[1] << 8) | (u32)(u8)tag[2];
}

LayerInfo* roomAddLayer(RoomInfo* roomInfo, int layerNo) {
    for (int i = 0; i < roomInfo->layerCount; i++) {
        if (roomInfo->layers[i].layerNo == layerNo) {
            return nullptr;
        }
    }
    if (roomInfo->layerCount >= 15) {
        return nullptr;
    }
    LayerInfo* layer = &roomInfo->layers[roomInfo->layerCount++];
    layer->layerNo = layerNo;
    layer->spawnCount = 0;
    return layer;
}

JKRArchive* mountRoomArchive(const char* stageId, const fs::path& stageDir, int roomNo, int fileLayer) {
    char arcName[32];
    snprintf(arcName, sizeof(arcName), "R%02d_%02d.arc", roomNo, fileLayer);

    char dvdPath[128];
    snprintf(dvdPath, sizeof(dvdPath), "/res/Stage/%s/%s", stageId, arcName);

    if (JKRArchive* arc = JKRArchive::mount(dvdPath, JKRArchive::MOUNT_MEM, nullptr, JKRArchive::MOUNT_DIRECTION_HEAD)) {
        return arc;
    }

    std::string hostPath = (stageDir / arcName).string();
    return JKRArchive::mount(hostPath.c_str(), JKRArchive::MOUNT_MEM, nullptr, JKRArchive::MOUNT_DIRECTION_HEAD);
}

const stage_actor_data_class* findSpawnEntries(const dStage_fileHeader* dzr, u32 dzrSize, const dStage_nodeHeader& chunk) {
    const u8* base = (const u8*)dzr;
    const u8* entries = chunk.m_offset.isRelocated() ? (const u8*)chunk.m_offset.get() : base + chunk.m_offset.value;

    const s64 start = entries - base;
    const s64 end = start + (s64)chunk.m_entryNum * (s64)sizeof(stage_actor_data_class);
    if (start < 0 || end > (s64)dzrSize) {
        return nullptr;
    }
    return (const stage_actor_data_class*)entries;
}

void scanDzrLayersAndSpawns(const dStage_fileHeader* dzr, u32 dzrSize, RoomInfo* roomInfo, LayerInfo* mainLayer) {
    if (!dzr || !roomInfo || dzrSize < sizeof(dzr->m_chunkCount)) {
        return;
    }

    const int chunkCount = dzr->m_chunkCount;
    const u32 maxChunkCount = (dzrSize - sizeof(dzr->m_chunkCount)) / sizeof(dStage_nodeHeader);
    if (chunkCount <= 0 || chunkCount > 1024 || (u32)chunkCount > maxChunkCount) {
        return;
    }

    for (int i = 0; i < chunkCount; i++) {
        const dStage_nodeHeader& chunk = dzr->m_nodes[i];
        const u32 tag = chunk.m_tag;
        const u32 prefix = tag >> 8;
        const char suffix = (char)(tag & 0xFF);

        if (tag == fourcc("PLYR")) {
            const stage_actor_data_class* entries = findSpawnEntries(dzr, dzrSize, chunk);
            if (mainLayer && entries) {
                for (int e = 0; e < chunk.m_entryNum; e++) {
                    const fopAcM_prmBase_class& entry = entries[e].base;
                    const int entryRoom = (int)(entry.parameters & 0x3F);
                    if (entryRoom != 0x3F && entryRoom != roomInfo->roomNo) {
                        continue;
                    }
                    layerAddSpawn(mainLayer, entry.angle.z & 0xFF);
                }
            }
        } else if (prefix == threecc("ACT") || prefix == threecc("SCO") ||
                   prefix == threecc("TRE") || prefix == threecc("Doo"))
        {
            int foundLayer = layerFromTag(suffix);
            if (foundLayer != -1) {
                roomAddLayer(roomInfo, foundLayer);
            }
        }
    }
}

fs::path resolveStageDirectory(const char* stageId) {
    if (!stageId || !stageId[0]) return {};

    const char* dvdRoot = DVDGetRoot();
    if (dvdRoot && dvdRoot[0]) {
        fs::path p = fs::path(dvdRoot) / "files" / "res" / "Stage" / stageId;
        if (fs::exists(p)) return p;
    }

#if PC_MOD
    const auto* def = cr::mod::api::StageManager::instance().findStage(stageId);
    if (def) {
        const fs::path arcPath(def->arcPath);
        if (arcPath.is_absolute() && fs::exists(arcPath)) {
            return arcPath;
        }

        auto tryModDir = [&](const fs::path& base) -> fs::path {
            if (base.empty()) return {};
            for (const auto& candidate : { base / arcPath, base / "assets" / arcPath, base / "assets" / "overrides" / arcPath }) {
                if (fs::exists(candidate)) return candidate;
            }
            return {};
        };

        if (!def->modId.empty()) {
            if (auto rec = cr::mod::registry::find(def->modId)) {
                if (fs::path p = tryModDir(rec->dir); !p.empty()) return p;
            }
        }

        for (const auto& mod : cr::mod::registry::snapshot()) {
            if (fs::path p = tryModDir(mod.dir); !p.empty()) return p;
        }

        if (fs::exists(arcPath)) return arcPath;
    }

    for (const auto& mod : cr::mod::registry::snapshot()) {
        for (const auto& sub : { fs::path("assets") / "overrides" / "res" / "Stage" / stageId,
                                 fs::path("assets") / "res" / "Stage" / stageId,
                                 fs::path("res") / "Stage" / stageId }) {
            fs::path p = mod.dir / sub;
            if (fs::exists(p)) return p;
        }
    }
#endif

    return {};
}

void scanStage(const char* stageId, ScanResult* out) {
    memset(out, 0, sizeof(*out));
    if (!stageId || !stageId[0]) {
        return;
    }

    strncpy(out->stageId, stageId, sizeof(out->stageId) - 1);
    out->stageId[sizeof(out->stageId) - 1] = '\0';

    fs::path stageDir = resolveStageDirectory(stageId);
    if (stageDir.empty()) {
        const char* dvdRoot = DVDGetRoot();
        stageDir = fs::path(dvdRoot ? dvdRoot : "") / "files" / "res" / "Stage" / stageId;
    }

    struct RoomTempInfo {
        int roomNo;
        std::vector<int> fileLayers;
    };
    std::vector<RoomTempInfo> foundRooms;

    try {
        if (fs::exists(stageDir)) {
            for (const auto& entry : fs::directory_iterator(stageDir)) {
                if (!entry.is_regular_file()) {
                    continue;
                }

                std::string filename = entry.path().filename().string();

                int r, l;
                if (sscanf(filename.c_str(), "R%02d_%02d.arc", &r, &l) == 2) {
                    bool found = false;
                    for (auto& ri : foundRooms) {
                        if (ri.roomNo == r) {
                            ri.fileLayers.push_back(l);
                            found = true;
                            break;
                        }
                    }

                    if (!found) {
                        foundRooms.push_back({r, {l}});
                    }
                }
            }
        }
    }
    catch (const fs::filesystem_error&) {
        return;
    }

    out->valid = true;

    std::sort(foundRooms.begin(), foundRooms.end(), [](const RoomTempInfo& a, const RoomTempInfo& b) {
        return a.roomNo < b.roomNo;
    });

    for (const auto& ri : foundRooms) {
        if (out->roomCount >= 64) break;

        RoomInfo roomInfo = {};
        roomInfo.roomNo = ri.roomNo;

        for (int fileLayer : ri.fileLayers) {
            JKRArchive* arc = mountRoomArchive(stageId, stageDir, ri.roomNo, fileLayer);
            if (!arc) continue;

            LayerInfo* mainLayer = roomAddLayer(&roomInfo, fileLayer);
            const void* dzr = arc->getResource(0, "room.dzr");
            if (!dzr) {
                dzr = arc->getResource("room.dzr");
            }
            if (dzr) {
                scanDzrLayersAndSpawns((const dStage_fileHeader*)dzr, arc->getResSize(dzr), &roomInfo, mainLayer);
            }
            JKRUnmountArchive(arc);
        }

        for (int i = 0; i < roomInfo.layerCount - 1; i++) {
            for (int j = i + 1; j < roomInfo.layerCount; j++) {
                if (roomInfo.layers[i].layerNo > roomInfo.layers[j].layerNo) {
                    LayerInfo tmp = roomInfo.layers[i];
                    roomInfo.layers[i] = roomInfo.layers[j];
                    roomInfo.layers[j] = tmp;
                }
            }
        }

        out->rooms[out->roomCount++] = roomInfo;
    }
}

}

const Stage* Stages(int* countOut) {
    static std::vector<Stage> s_stagesList;
    static std::vector<std::pair<std::string, std::string>> s_modStages;

    s_stagesList.clear();
    s_modStages.clear();

    const int vanillaCount = (int)(sizeof(s_stages) / sizeof(s_stages[0]));
    s_stagesList.insert(s_stagesList.end(), s_stages, s_stages + vanillaCount);

#if PC_MOD
    for (const auto& [name, def] : cr::mod::api::StageManager::instance().stages()) {
        s_modStages.emplace_back(name, def.title.empty() ? name : def.title);
    }
    std::sort(s_modStages.begin(), s_modStages.end());
#endif

    for (const auto& [id, name] : s_modStages) {
        s_stagesList.push_back({id.c_str(), name.c_str()});
    }

    if (countOut) {
        *countOut = (int)s_stagesList.size();
    }
    return s_stagesList.data();
}

const char* StageName(const char* stageId) {
    if (!stageId) return nullptr;
    for (int i = 0; i < (int)(sizeof(s_stages) / sizeof(s_stages[0])); i++) {
        if (strcmp(s_stages[i].id, stageId) == 0) return s_stages[i].name;
    }
#if PC_MOD
    const auto* def = cr::mod::api::StageManager::instance().findStage(stageId);
    if (def && !def->title.empty()) {
        return def->title.c_str();
    }
#endif
    return nullptr;
}

const char* RoomName(const char* stage, int room) {
    if (!stage) return nullptr;
    if (strcmp(stage, "D_MN01") == 0) {
        if (room == 0) return "Entrance";
        if (room == 3) return "Central Room";
    }
    if (strcmp(stage, "D_MN04") == 0) {
        if (room == 1) return "Entrance";
        if (room == 3) return "Central Room";
        if (room == 14) return "Gor Amoto";
        if (room == 16) return "Gor Liggs";
        if (room == 17) return "Gor Ebizo";
    }
    if (strcmp(stage, "D_MN05") == 0) {
        if (room == 0) return "Central Room";
        if (room == 12) return "Boss Area";
        if (room == 22) return "Entrance";
    }
    if (strcmp(stage, "D_MN06") == 0) {
        if (room == 0) return "Entrance";
    }
    if (strcmp(stage, "D_MN07") == 0) {
        if (room == 0) return "Entrance";
        if (room == 16) return "Shop";
    }
    if (strcmp(stage, "D_MN08") == 0) {
        if (room == 0) return "Entrance";
        if (room == 10) return "Throne room";
    }
    if (strcmp(stage, "D_MN09") == 0) {
        if (room == 8) return "Treasure room";
        if (room == 11) return "Entrance";
        if (room == 15) return "Boss Key";
    }
    if (strcmp(stage, "D_MN10") == 0) {
        if (room == 0) return "Entrance";
        if (room == 2) return "Central Room";
    }
    if (strcmp(stage, "D_MN11") == 0) {
        if (room == 0) return "Entrance Hall";
        if (room == 1) return "Living Room";
        if (room == 2) return "Kitchen";
    }
    if (strcmp(stage, "F_SP103") == 0) {
        if (room == 0) return "Village Main";
        if (room == 1) return "Link's House Exterior";
    }
    if (strcmp(stage, "F_SP108") == 0) {
        if (room == 0) return "Woods Entrance";
        if (room == 1) return "Spirit Spring";
        if (room == 4) return "Coro's Shack";
        if (room == 5) return "Poison Mist Swamp";
        if (room == 6) return "Trill's Shop";
    }
    if (strcmp(stage, "F_SP109") == 0) {
        if (room == 0) return "Kakariko";
    }
    if (strcmp(stage, "F_SP114") == 0) {
        if (room == 0) return "Entrance";
        if (room == 1) return "Room 1 (BUG)";
        if (room == 2) return "Room 2 (BUG)";
    }
    if (strcmp(stage, "F_SP115") == 0) {
        if (room == 1) return "Spirit Spring";
    }
    if (strcmp(stage, "F_SP116") == 0) {
        if (room == 0) return "Central Square";
        if (room == 1) return "North Road (Castle Entrance)";
        if (room == 2) return "West Road";
        if (room == 3) return "East Road";
        if (room == 4) return "South Road";
    }
    if (strcmp(stage, "F_SP117") == 0) {
        if (room == 1) return "Room 1 (BUG)";
        if (room == 2) return "ToT Entrance";
        if (room == 3) return "Sacred Grove Entrance";
    }
    if (strcmp(stage, "F_SP118") == 0) {
        if (room == 0) return "Room 0 (BUG)";
        if (room == 3) return "Arbiter's Grounds Entrance";
    }
    if (strcmp(stage, "R_SP107") == 0) {
        if (room == 0) return "Starting Cell";
        if (room == 1) return "Sewer Passage";
        if (room == 2) return "Tower Exterior";
        if (room == 3) return "Zelda Tower";
    }
    if (strcmp(stage, "R_SP109") == 0) {
        if (room == 0) return "Sanctuary";
        if (room == 1) return "Barnes' Bombs";
        if (room == 2) return "Elde Inn";
        if (room == 3) return "Malo Mart";
        if (room == 4) return "Lookout Building";
        if (room == 5) return "Bomb Warehouse";
    }
    if (strcmp(stage, "R_SP116") == 0) {
        if (room == 5) return "Telma's Bar";
        if (room == 6) return "Underground Waterway (BUG)";
    }
    if (strcmp(stage, "R_SP160") == 0) {
        if (room == 0) return "Chudley's Shop";
        if (room == 1) return "Fanadi's Palace";
        if (room == 2) return "Medical Clinic";
        if (room == 3) return "Agitha's Castle";
        if (room == 4) return "Goron Shop";
        if (room == 5) return "Jovani's House";
    }
    return nullptr;
}

const char* LayerName(const char* stage, int room, int layer) {
    if (!stage) return nullptr;

    if (strcmp(stage, "F_SP127") == 0 || strcmp(stage, "R_SP127") == 0) {
        if (layer == 0) return "Spring";
        if (layer == 1) return "Summer";
        if (layer == 2) return "Fall";
        if (layer == 3) return "Winter";
    }

    if (strcmp(stage, "F_SP102") == 0) {
        if (layer == 0) return "Chasing King Bulbin";
        if (layer == 4) return "Bridge Fight";
        if (layer == 8) return "Cutscene";
        if (layer == 10) return "Title Screen";
        if (layer == 11) return "Credits";
    }

    if (strcmp(stage, "F_SP103") == 0 && room == 0) {
        if (layer == 0) return "Day 1";
        if (layer == 7) return "Day 2";
        if (layer == 4) return "Day 3 (Epona Tamed)";
        if (layer == 1) return "Night (Escaped Sewers)";
        if (layer == 2) return "Post-Twilight (Cleared Faron)";
        if (layer == 6) return "Initial";
        if (layer == 3) return "Slingshot training";
        if (layer == 8) return "Sword training";
    }

    if (strcmp(stage, "F_SP103") == 0 && room == 1) {
        if (layer == 0) return "Day 3";
        if (layer == 1) return "Wolf Link (Sword & Shield)";
        if (layer == 2) return "Hero Link";
        if (layer == 4) return "Day 2";
        if (layer == 5) return "Tutorial: Slingshot";
        if (layer == 8) return "Tutorial: Sword";
        if (layer == 9) return "Cutscene: Day 1 Start";
        if (layer == 3) return "Initial";
    }

    if (strcmp(stage, "F_SP104") == 0 && room == 1) {
        if (layer == 3) return "Day 1";
        if (layer == 0) return "Day 2";
        if (layer == 4) return "Escaped Sewers";
        if (layer == 2) return "Post-Twilight";
        if (layer == 1) return "Initial";
    }

    if (strcmp(stage, "F_SP109") == 0) {
        if (layer == 4) return "Zora Queen Event";
    }

    if (strcmp(stage, "F_SP00") == 0) {
        if (layer == 5)  return "Day 1 (10 Goats)";
        if (layer == 13) return "Day 1 (After Goats)";
        if (layer == 11) return "Day 1 Finished";
        if (layer == 9)  return "Day 3: Goat Chase Prep";
        if (layer == 10) return "Day 3: After Ilia Takes Epona";
        if (layer == 4)  return "20 Goat Herd";
        if (layer == 1)  return "Night (Escaped Sewers)";
        if (layer == 2)  return "Post-Twilight";
        if (layer == 12) return "Initial";
    }

    if (strcmp(stage, "F_SP112") == 0) {
        if (layer == 1 || layer == 3 || layer == 6) return "Iza's Rapid Ride";
        if (layer == 4) return "Fruit-Pop-Flight";
    }

    if (strcmp(stage, "F_SP115") == 0 && room == 0) {
        if (layer == 3 || layer == 10) return "Sky Cannon Ready";
    }

    if (strcmp(stage, "F_SP116") == 0 && room == 1) {
        if (layer == 3) return "Dog room";
        if (layer == 9) return "Castle barrier lifted";
    }

    if (strcmp(stage, "F_SP121") == 0 && (room == 7 || room == 9 || room == 10 || room == 13 || room == 14)) {
        if (layer == 13 || layer == 14) return "BUG";
    }
    if (strcmp(stage, "F_SP121") == 0 || strcmp(stage, "F_SP122") == 0) {
        if (layer == 4) return "Started Midna's Hour";
        if (layer == 6) return "Completed Midna's Hour";
        if (layer == 0) return "Post-Telma Escort";
        if (layer == 13) return "Post-Meteor Warp";
    }
    if (strcmp(stage, "F_SP121") == 0 && (room == 4 || room == 2)) {
        if (layer == 14) return "BUG";
    }

    if (strcmp(stage, "F_SP118") == 0 && room == 3) {
        if (layer == 1) return "Burned Tent";
        if (layer == 2) return "BUG";
    }
    if (strcmp(stage, "F_SP118") == 0 && room == 0) {
        if (layer == 1) return "Burned Tent";
        if (layer == 2) return "Cleared Arbiter's";
        if (layer == 3) return "Mirror Fixed";
    }

    if (strcmp(stage, "D_MN05A") == 0 && room == 10) {
        if (layer == 4) return "Beta fight";
    }

    if (strcmp(stage, "D_MN08A") == 0 && room == 10) {
        if (layer == 0) return "Initial";
        if (layer == 1) return "Defeated Zant";
    }

    if (strcmp(stage, "D_MN09") == 0 && room == 2) {
        if (layer == 1) return "Miniboss fight";
    }
    if (strcmp(stage, "D_MN09") == 0 && room == 14) {
        if (layer == 5) return "Beta room ?";
    }

    if (strcmp(stage, "D_MN11A") == 0) {
        if (layer == 0) return "Boss fight";
        if (layer == 4) return "Boss defeated";
    }

    if (strcmp(stage, "R_SP107") == 0) {
        if (layer == 11) return "Twilight (Initial)";
        if (layer == 13) return "Post-Zelda (Tower)";
    }

    if (strcmp(stage, "R_SP109") == 0 && room == 0) {
        if (layer == 13) return "Beta room";
    }

    if (strcmp(stage, "R_SP116") == 0) {
        if (layer == 8 || layer == 9 || layer == 10 || layer == 13 || layer == 14) return "BUG";
    }

    if (strcmp(stage, "R_SP160") == 0 && room == 0) {
        if (layer == 0) return "Chudley's Fine Goods";
        if (layer == 1) return "Malo Mart";
        if (layer == 12) return "Beta Shop";
    }

    if (strcmp(stage, "R_SP209") == 0) {
        if (layer == 7) return "Twilight bugs (unused)";
        if (layer == 14) return "Twilight";
    }

    if (strcmp(stage, "D_MN09A") == 0) {
        if (layer == 0) return "Possessed Zelda";
        if (layer == 1) return "Beast Ganon";
    }

    if (strcmp(stage, "D_MN09C") == 0) {
        if (layer == 10) return "Final fight";
    }

    if (strcmp(stage, "R_SP300") == 0) {
        if (layer == 8) return "Ending";
    }

    if (layer == 0) return "Default";
    if (layer == 14) return "Events";

    return nullptr;
}

int DefaultSpawn(const char* stage, int room) {
    if (stage && strstr(stage, "D_MN08") && room == 10) return 1;
    if (stage && strcmp(stage, "D_MN09C") == 0) return 22;
    if (stage && strcmp(stage, "R_SP300") == 0) return 20;
    return 0;
}

int ForcedLayer(const char* stage, int room) {
    (void)room;
    if (stage && strstr(stage, "R_SP107")) return 14;
    if (stage && strcmp(stage, "D_MN09C") == 0) return 10;
    if (stage && strcmp(stage, "R_SP300") == 0) return 8;
    return -1;
}

const ScanResult* Scan(const char* stageId) {
    if (!stageId || !stageId[0]) {
        return nullptr;
    }
    if (const ScanResult* hit = findCachedScan(stageId)) {
        return hit;
    }
    std::unique_ptr<ScanResult> fresh(new ScanResult());
    scanStage(stageId, fresh.get());
    while (s_scanCache.size() >= kScanCacheMax) {
        s_scanCache.erase(s_scanCache.begin());
    }
    ScanResult* raw = fresh.get();
    s_scanCache.push_back(std::move(fresh));
    return raw;
}

const ScanResult* Rescan(const char* stageId) {
    if (!stageId || !stageId[0]) {
        return nullptr;
    }
    dropCachedScan(stageId);
    return Scan(stageId);
}

Resolved ResolveWarp(const char* stage, int room, int spawn, int layer) {
    Resolved res;
    res.room = room;
    res.spawn = spawn;
    res.layer = layer;
    res.ok = false;

    const ScanResult* scan = Scan(stage);
    if (!scan || !scan->valid) {
        return res;
    }

    const RoomInfo* roomInfo = nullptr;
    for (int i = 0; i < scan->roomCount; i++) {
        if (scan->rooms[i].roomNo == room) {
            roomInfo = &scan->rooms[i];
            break;
        }
    }
    if (!roomInfo) {
        return res;
    }

    int outLayer = layer;
    const int forced = ForcedLayer(stage, room);
    if (forced != -1) {
        outLayer = forced;
    } else if (layer != -1) {
        bool layerPresent = false;
        for (int i = 0; i < roomInfo->layerCount; i++) {
            if (roomInfo->layers[i].layerNo == layer) {
                layerPresent = true;
                break;
            }
        }
        if (!layerPresent && roomInfo->layerCount > 0) {
            outLayer = roomInfo->layers[0].layerNo;
        }
    }

    const LayerInfo* layerInfo = nullptr;
    if (roomInfo->layerCount > 0) {
        layerInfo = &roomInfo->layers[0];
        if (outLayer != -1) {
            for (int i = 0; i < roomInfo->layerCount; i++) {
                if (roomInfo->layers[i].layerNo == outLayer) {
                    layerInfo = &roomInfo->layers[i];
                    break;
                }
            }
        }
    }

    int outSpawn = spawn;
    if (layerInfo && layerInfo->spawnCount > 0) {
        bool spawnPresent = false;
        for (int i = 0; i < layerInfo->spawnCount; i++) {
            if (layerInfo->spawns[i] == spawn) {
                spawnPresent = true;
                break;
            }
        }
        if (!spawnPresent) {
            const int defSpawn = DefaultSpawn(stage, room);
            bool defPresent = false;
            for (int i = 0; i < layerInfo->spawnCount; i++) {
                if (layerInfo->spawns[i] == defSpawn) {
                    defPresent = true;
                    break;
                }
            }
            outSpawn = defPresent ? defSpawn : layerInfo->spawns[0];
        }
    }

    if (outLayer >= 15) {
        outLayer = -1;
    }

    res.room = room;
    res.spawn = outSpawn;
    res.layer = outLayer;
    res.ok = true;
    return res;
}

}
