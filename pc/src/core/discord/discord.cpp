#include "cr/core/discord/discord.hpp"

#if CR_DISCORD_RPC

#include "d/d_com_inf_game.h"
#include "cr/debug/dev/warp_targets.hpp"
#include <rainfall/extras/discord/rpc.hpp>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace cr::discord {

namespace {

constexpr const char* kApplicationId = "1488962817624117339";
constexpr int kPresenceIntervalTicks = 150;

bool sInitialized = false;
int64_t sStartTime = 0;
int sTicks = 0;
std::string sLastDetails;
std::string sLastState;

const char* areaName(const char* stageName) {
    if (stageName == nullptr || stageName[0] == '\0') {
        return "Title Screen";
    }
    if (const char* resolved = cr::dev::warptargets::StageName(stageName)) {
        return resolved;
    }
    switch (stageName[0]) {
    case 'F': return "Hyrule Field";
    case 'R': return "Indoors";
    case 'D': return "Dungeon";
    default: return "Exploring";
    }
}

void updatePresence() {
    const char* stageName = dComIfGp_getStartStageName();
    const char* area = areaName(stageName);
    const bool inDungeon = stageName != nullptr && stageName[0] == 'D';
    char details[128];
    char state[128];

    std::snprintf(details, sizeof(details), "%d/%d Hearts  |  %d Rupees",
                  dComIfGs_getLife() / 4, dComIfGs_getMaxLife() / 5, dComIfGs_getRupee());
    if (inDungeon) {
        std::snprintf(state, sizeof(state), "In %s  |  %d Keys  |  Boss Key: %s", area,
                      dComIfGs_getKeyNum(), dComIfGs_isDungeonItemBossKey() ? "Yes" : "No");
    } else {
        std::snprintf(state, sizeof(state), "In %s", area);
    }

    if (sLastDetails == details && sLastState == state) {
        return;
    }
    sLastDetails = details;
    sLastState = state;

    rainfall::discord::Presence presence = {};
    presence.details = details;
    presence.state = state;
    presence.startTimestamp = sStartTime;
    rainfall::discord::SetPresence(presence);
}

}  // namespace

void init() {
    if (sInitialized) {
        return;
    }
    sStartTime = static_cast<int64_t>(std::time(nullptr));
    rainfall::discord::Init(kApplicationId);
    sInitialized = true;
}

void tick() {
    if (!sInitialized) {
        return;
    }
    rainfall::discord::Update();
    if (sTicks++ % kPresenceIntervalTicks == 0) {
        updatePresence();
    }
}

void shutdown() {
    if (!sInitialized) {
        return;
    }
    rainfall::discord::Shutdown();
    sInitialized = false;
}

}  // namespace cr::discord

#else

namespace cr::discord {
void init() {}
void tick() {}
void shutdown() {}
}  // namespace cr::discord

#endif
