#ifndef CR_MOD_BMG_HPP
#define CR_MOD_BMG_HPP

#include <cstddef>

#include "dolphin/types.h"

namespace cr::mod::bmg {
    void onSetMessageIndex(void* msgObj, u32 msgId, u32 revoArg, int setCtrl);
    void onSetMessageID(void* ctrl, u32 msgId);
    void onSetMessageCode(void* ctrl, u16 groupId, u16 messageIndex);
    void onGetString(u32 stringId, char* out, size_t outCap);
    void onFlowMessage(u32 flowId, u16 infIndex, u32 msgId);
    void onShopSlotsReady(const u8* itemNos, const u16* msgIndices, u8 count);
    void setActiveShopItem(u8 vanillaItem);
    void clearActiveShopItem();
    u8 getActiveShopItem();
    bool shouldSkipBottleCheck(u8 itemNo);
    u32 fontColor(u8 colorNo);
}

#endif
