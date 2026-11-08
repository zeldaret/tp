#ifndef CR_MOD_API_LAYOUT_HPP
#define CR_MOD_API_LAYOUT_HPP

#include "cr/mod/module.hpp"

#include "dolphin/types.h"

#include <string>
#include <string_view>
#include <vector>

struct lua_State;

namespace cr::mod::api {

struct LayoutAnimConfig {
    const char* bck = nullptr;
    const char* bpk = nullptr;
    const char* btk = nullptr;
    const char* pane = nullptr;
    const char* animArchive = nullptr;
    int animMsgArchive = -1;
    bool useMain2D = false;
};

struct LayoutCaptureOptions {
    const char* pane = nullptr;
    int pad = 0;
    int padTop = -1;
    int padRight = -1;
    int padBottom = -1;
    int padLeft = -1;
};

class LayoutManager : public IModModule {
public:
    static LayoutManager &instance();

    bool load(const char* bloName, u32 priority, int msgArchiveIndex,
              const char* archivePath, bool useMain2D,
              const LayoutAnimConfig* anim = nullptr);
    void unload();
    bool getSize(f32* outW, f32* outH);
    void setFrame(f32 frame);
    f32 advanceFrame(f32 delta, bool loop);
    f32 getFrameMax();
    bool getPaneBounds(const char* paneName, f32* outX, f32* outY, f32* outW, f32* outH);
    void listPanes(std::vector<std::string>& outNames);
    bool captureToAsset(std::string_view modId, const char* relAssetPath,
                        const LayoutCaptureOptions* opts, std::string& outAssetKey,
                        int* outW, int* outH);
    bool updateAsset(std::string_view modId, const char* relAssetPath);

    void releaseMod(std::string_view modId);
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }

private:
    LayoutManager() = default;
};

int openCourageLayout(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_LAYOUT_HPP
