#ifndef CR_MOD_API_J2D_HPP
#define CR_MOD_API_J2D_HPP

#include "cr/mod/module.hpp"

#include "dolphin/types.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

struct lua_State;

namespace cr::mod::api {

class J2DManager : public IModModule {
public:
    static J2DManager &instance();

    void clear();
    void setOverride(u32 msgId, const char *text, size_t len);
    void setFlowOverride(u32 flowId, const char *text, size_t len);
    void setArchiveOverride(u8 archive, u32 msgId, const char *text, size_t len);
    void setFlowNodeOverride(u32 flowId, u16 infIndex, const char *text, size_t len);
    bool hasOverride(u32 msgId) const;
    u32 overrideCount() const;
    void setDebug(bool enabled);
    bool getDebug() const;

    void releaseMod(std::string_view modId);
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { clear(); }

    void onSetMessageIndex(void *msgObj, u32 msgId, u32 revoArg, int setCtrl);
    void onSetMessageID(void *ctrl, u32 msgId);
    void onSetMessageCode(void *ctrl, u16 groupId, u16 messageIndex);
    void onGetString(u32 stringId, char *out, size_t outCap);
    void onFlowMessage(u32 flowId, u16 infIndex, u32 msgId);
    void onShopSlotsReady(const u8 *itemNos, const u16 *msgIndices, u8 count);
    void setActiveShopItem(u8 vanillaItem);
    void clearActiveShopItem();
    u8 getActiveShopItem() const;

    void bindShopHandlers(lua_State *L);
    bool shouldSkipBottleCheck(u8 itemNo);

    void setMinimapVisible(bool visible) { m_minimapVisible = visible; }
    bool isMinimapVisible() const { return m_minimapVisible; }

private:
    J2DManager() = default;
    bool m_minimapVisible = true;
};

int openCourageJ2d(lua_State *L);

bool shouldDrawMinimap();

} // namespace cr::mod::api

#endif // CR_MOD_API_J2D_HPP

