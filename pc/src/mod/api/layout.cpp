#include "cr/mod/api/layout.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/host.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/utility/log.hpp"

#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DAnimation.h"
#include "JSystem/J2DGraph/J2DPane.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "d/d_com_inf_game.h"
#include "d/d_pane_class.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#pragma clang diagnostic pop

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <future>
#include <memory>
#include <string>
#include <vector>

CR_FILENAME_LOGGER();

namespace cr::mod::api {
namespace {

J2DScreen* s_screen = nullptr;
JKRArchive* s_ownedArchive = nullptr;
JKRArchive* s_ownedAnimArchive = nullptr;
std::string s_assetKey;
std::string s_loadedModId;

J2DAnmTransform* s_bck = nullptr;
J2DAnmColor* s_bpk = nullptr;
J2DAnmTextureSRTKey* s_btk = nullptr;
J2DPane* s_animPane = nullptr;
f32 s_frame = 0.0f;
bool s_hasAnims = false;
std::unordered_map<u64, J2DPane*> s_paneCache;

void clearAnimations() {
    if (s_animPane) {
        if (s_bck) s_animPane->setAnimation((J2DAnmTransform*)nullptr);
        if (s_bpk) s_animPane->setAnimation((J2DAnmColor*)nullptr);
        if (s_btk) s_animPane->setAnimation((J2DAnmTextureSRTKey*)nullptr);
    }
    delete s_bck; s_bck = nullptr;
    delete s_bpk; s_bpk = nullptr;
    delete s_btk; s_btk = nullptr;
    s_animPane = nullptr;
    s_frame = 0.0f;
    s_hasAnims = false;
}

JKRArchive* resolveArchive(int msgArchiveIndex, const char* archivePath, bool useMain2D, JKRArchive** outOwned) {
    if (outOwned) *outOwned = nullptr;
    if (useMain2D) {
        return dComIfGp_getMain2DArchive();
    }
    if (archivePath && archivePath[0]) {
        JKRArchive* arc = JKRArchive::mount(archivePath, JKRArchive::MOUNT_MEM, nullptr, JKRArchive::MOUNT_DIRECTION_HEAD);
        if (arc) {
            if (outOwned) *outOwned = arc;
            return arc;
        }
        LOG_WARN("layout: failed to mount custom archive '{}'", archivePath);
    }
    if (msgArchiveIndex >= 0) {
        return dComIfGp_getMsgArchive(msgArchiveIndex);
    }
    return nullptr;
}

u64 stringToJ2DTag(const char* name) {
    if (!name || !name[0]) return 0;
    u64 tag = 0;
    size_t len = std::strlen(name);
    if (len > 8) len = 8;
    for (size_t i = 0; i < len; ++i) tag = (tag << 8) | static_cast<u8>(name[i]);
    return tag;
}

std::string tagToString(u64 tag) {
    char buf[9] = {};
    for (int i = 0; i < 8; ++i) {
        const char c = static_cast<char>((tag >> (56 - i * 8)) & 0xFF);
        if (!c) break;
        buf[i] = c;
    }
    return std::string(buf);
}

void collectPaneNames(J2DPane* pane, std::vector<std::string>& out) {
    if (!pane) return;
    const std::string name = tagToString(pane->mInfoTag);
    if (!name.empty()) out.push_back(name);
    for (JSUTreeIterator<J2DPane> it(pane->getFirstChild()); it != pane->getEndChild(); ++it) {
        collectPaneNames(*it, out);
    }
}

J2DPane* findPaneByName(J2DPane* root, const char* name) {
    if (!root || !name || !name[0]) return nullptr;
    const u64 tag = stringToJ2DTag(name);
    auto it = s_paneCache.find(tag);
    if (it != s_paneCache.end()) return it->second;
    J2DPane* pane = root->search(tag);
    if (pane) {
        s_paneCache[tag] = pane;
    }
    return pane;
}

bool prepareLayoutFrame() {
    if (!s_screen) return false;
    if (s_hasAnims) {
        if (s_bck) s_bck->setFrame(s_frame);
        if (s_bpk) s_bpk->setFrame(s_frame);
        if (s_btk) s_btk->setFrame(s_frame);
        if (s_animPane) {
            s_animPane->animationTransform();
        } else {
            s_screen->animation();
        }
    }
    return true;
}

bool savePng(const std::filesystem::path& outPath, int w, int h, std::vector<u8> rgba) {
    std::error_code ec;
    std::filesystem::create_directories(outPath.parent_path(), ec);
    std::thread([outPath, w, h, buf = std::move(rgba)]() {
        stbi_write_png(outPath.string().c_str(), w, h, 4, buf.data(), w * 4);
    }).detach();
    return true;
}

} // namespace

LayoutManager &LayoutManager::instance() {
    static LayoutManager s_instance;
    return s_instance;
}

bool LayoutManager::load(const char* bloName, u32 priority, int msgArchiveIndex,
                         const char* archivePath, bool useMain2D,
                         const LayoutAnimConfig* anim) {
    unload();

    if (!bloName || !bloName[0]) {
        LOG_WARN("layout: missing blo name");
        return false;
    }

    JKRArchive* arc = resolveArchive(msgArchiveIndex, archivePath, useMain2D, &s_ownedArchive);
    if (!arc) {
        LOG_WARN("layout: no archive available for '{}'", bloName);
        return false;
    }

    s_screen = new J2DScreen();
    if (!s_screen->setPriority(bloName, priority, arc)) {
        LOG_WARN("layout: setPriority failed for '{}'", bloName);
        delete s_screen;
        s_screen = nullptr;
        if (s_ownedArchive) {
            s_ownedArchive->unmount();
            s_ownedArchive = nullptr;
        }
        return false;
    }

    dPaneClass_showNullPane(s_screen);
    s_loadedModId = std::string(activeModId());
    return true;
}

void LayoutManager::unload() {
    clearAnimations();
    s_assetKey.clear();
    s_loadedModId.clear();
    s_paneCache.clear();
    if (s_screen) {
        delete s_screen;
        s_screen = nullptr;
    }
    if (s_ownedAnimArchive) {
        s_ownedAnimArchive->unmount();
        s_ownedAnimArchive = nullptr;
    }
    if (s_ownedArchive) {
        s_ownedArchive->unmount();
        s_ownedArchive = nullptr;
    }
}

bool LayoutManager::getSize(f32* outW, f32* outH) {
    if (!s_screen) return false;
    if (outW) *outW = s_screen->getWidth();
    if (outH) *outH = s_screen->getHeight();
    return true;
}

void LayoutManager::setFrame(f32 frame) {
    s_frame = frame;
}

f32 LayoutManager::advanceFrame(f32 delta, bool loop) {
    if (!s_hasAnims || delta == 0.0f) return s_frame;
    s_frame += delta;
    const f32 maxFrame = getFrameMax();
    if (maxFrame <= 0.0f) return s_frame;
    if (loop) {
        while (s_frame >= maxFrame) s_frame -= maxFrame;
        while (s_frame < 0.0f) s_frame += maxFrame;
    } else if (s_frame > maxFrame) {
        s_frame = maxFrame;
    } else if (s_frame < 0.0f) {
        s_frame = 0.0f;
    }
    return s_frame;
}

f32 LayoutManager::getFrameMax() {
    f32 maxFrame = 0.0f;
    if (s_bck) maxFrame = std::max(maxFrame, static_cast<f32>(s_bck->getFrameMax()));
    if (s_bpk) maxFrame = std::max(maxFrame, static_cast<f32>(s_bpk->getFrameMax()));
    if (s_btk) maxFrame = std::max(maxFrame, static_cast<f32>(s_btk->getFrameMax()));
    return maxFrame;
}

bool LayoutManager::getPaneBounds(const char* paneName, f32* outX, f32* outY, f32* outW, f32* outH) {
    if (!prepareLayoutFrame() || !s_screen) return false;
    J2DPane* pane = findPaneByName(s_screen, paneName);
    if (!pane) return false;
    const auto& b = pane->getGlbBounds();
    if (outX) *outX = b.i.x;
    if (outY) *outY = b.i.y;
    if (outW) *outW = b.getWidth();
    if (outH) *outH = b.getHeight();
    return true;
}

void LayoutManager::listPanes(std::vector<std::string>& outNames) {
    outNames.clear();
    if (!prepareLayoutFrame() || !s_screen) return;
    collectPaneNames(s_screen, outNames);
}

bool LayoutManager::captureToAsset(std::string_view modId, const char* relAssetPath,
                                   const LayoutCaptureOptions* opts, std::string& outAssetKey,
                                   int* outW, int* outH) {
    if (!s_screen || !relAssetPath || !relAssetPath[0]) return false;
    const int w = static_cast<int>(s_screen->getWidth());
    const int h = static_cast<int>(s_screen->getHeight());
    if (w <= 0 || h <= 0) return false;

    std::vector<u8> px(static_cast<size_t>(w * h * 4), 0);
    const std::filesystem::path dest = host().modDir(modId) / "assets" / relAssetPath;
    savePng(dest, w, h, std::move(px));

    outAssetKey = std::string(modId) + "/" + relAssetPath;
    s_assetKey = outAssetKey;
    if (outW) *outW = w;
    if (outH) *outH = h;
    return true;
}

bool LayoutManager::updateAsset(std::string_view modId, const char* relAssetPath) {
    std::string key;
    int w = 0, h = 0;
    return captureToAsset(modId, relAssetPath, nullptr, key, &w, &h);
}

void LayoutManager::releaseMod(std::string_view modId) {
    if (!s_loadedModId.empty() && s_loadedModId == modId) {
        unload();
    }
}

void LayoutManager::shutdown() {
    unload();
}

int openCourageLayout(lua_State *L) {
    sol::state_view lua(L);
    sol::table layout = lua.create_table();

    layout["load"] = [](sol::this_state s, sol::table t) -> bool {
        sol::optional<std::string> bloOpt = t["blo"];
        if (!bloOpt) luaL_error(s, "Layout.load: blo is required");
        std::string blo = *bloOpt;

        std::string archive = t["archive"].get_or(std::string(""));
        const u32 priority = t["priority"].get_or(static_cast<u32>(0x20000));
        const int msgArchive = t["msgArchive"].get_or(0);
        const bool useMain2D = t["useMain2D"].get_or(false);

        LayoutAnimConfig anim{};
        std::string bck_s = t["bck"].get_or(std::string(""));
        std::string bpk_s = t["bpk"].get_or(std::string(""));
        std::string btk_s = t["btk"].get_or(std::string(""));
        std::string pane_s = t["animPane"].get_or(std::string(""));
        std::string animArchive_s = t["animArchive"].get_or(std::string(""));

        anim.bck = bck_s.empty() ? nullptr : bck_s.c_str();
        anim.bpk = bpk_s.empty() ? nullptr : bpk_s.c_str();
        anim.btk = btk_s.empty() ? nullptr : btk_s.c_str();
        anim.pane = pane_s.empty() ? nullptr : pane_s.c_str();
        anim.animArchive = animArchive_s.empty() ? nullptr : animArchive_s.c_str();
        anim.animMsgArchive = t["animMsgArchive"].get_or(-1);
        anim.useMain2D = t["animUseMain2D"].get_or(useMain2D);

        const bool hasAnim = (anim.bck && anim.bck[0]) || (anim.bpk && anim.bpk[0]) || (anim.btk && anim.btk[0]);
        return LayoutManager::instance().load(blo.c_str(), priority, msgArchive,
                                              archive.empty() ? nullptr : archive.c_str(),
                                              useMain2D, hasAnim ? &anim : nullptr);
    };

    layout["unload"] = []() {
        LayoutManager::instance().unload();
    };

    layout["getSize"] = [](sol::this_state s) -> sol::object {
        sol::state_view l(s);
        f32 w = 0.0f, h = 0.0f;
        if (!LayoutManager::instance().getSize(&w, &h)) {
            return sol::make_object(s, sol::lua_nil);
        }
        return sol::make_object(s, std::make_tuple(w, h));
    };

    layout["capture"] = [](sol::this_state s, sol::optional<const char*> relOpt, sol::optional<sol::table> optsOpt) -> sol::object {
        sol::state_view l(s);
        const char* rel = relOpt.value_or("cache/layout.png");
        std::string_view modId = activeModId();
        if (modId.empty()) luaL_error(s, "Layout.capture called outside mod load context");

        LayoutCaptureOptions opts{};
        const LayoutCaptureOptions* optsPtr = nullptr;
        std::string paneStr;
        if (optsOpt) {
            paneStr = optsOpt->get_or("pane", std::string(""));
            opts.pane = paneStr.empty() ? nullptr : paneStr.c_str();
            opts.pad = optsOpt->get_or("pad", 0);
            opts.padTop = optsOpt->get_or("padTop", -1);
            opts.padRight = optsOpt->get_or("padRight", -1);
            opts.padBottom = optsOpt->get_or("padBottom", -1);
            opts.padLeft = optsOpt->get_or("padLeft", -1);
            optsPtr = &opts;
        }

        std::string assetKey;
        int w = 0, h = 0;
        if (!LayoutManager::instance().captureToAsset(modId, rel, optsPtr, assetKey, &w, &h)) {
            return sol::make_object(s, sol::lua_nil);
        }
        return sol::make_object(s, std::make_tuple(assetKey, w, h));
    };

    layout["paneBounds"] = [](sol::this_state s, const char* pane, sol::optional<const char*> relativeTo) -> sol::object {
        sol::state_view l(s);
        f32 x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        if (!LayoutManager::instance().getPaneBounds(pane, &x, &y, &w, &h)) {
            return sol::make_object(s, sol::lua_nil);
        }
        if (relativeTo && *relativeTo && (*relativeTo)[0]) {
            f32 rx = 0.0f, ry = 0.0f, rw = 0.0f, rh = 0.0f;
            if (LayoutManager::instance().getPaneBounds(*relativeTo, &rx, &ry, &rw, &rh)) {
                x -= rx;
                y -= ry;
            }
        }
        return sol::make_object(s, std::make_tuple(x, y, w, h));
    };

    layout["listPanes"] = [](sol::this_state s) -> sol::table {
        sol::state_view l(s);
        std::vector<std::string> names;
        LayoutManager::instance().listPanes(names);
        sol::table out = l.create_table(names.size(), 0);
        for (size_t i = 0; i < names.size(); ++i) {
            out[static_cast<int>(i + 1)] = names[i];
        }
        return out;
    };

    layout["setFrame"] = [](f32 frame) {
        LayoutManager::instance().setFrame(frame);
    };

    layout["advance"] = [](f32 delta, sol::optional<bool> loop) -> f32 {
        return LayoutManager::instance().advanceFrame(delta, loop.value_or(true));
    };

    layout["getFrameMax"] = []() -> f32 {
        return LayoutManager::instance().getFrameMax();
    };

    layout["update"] = [](sol::this_state s, sol::optional<const char*> relOpt) -> bool {
        const char* rel = relOpt.value_or("cache/layout.png");
        std::string_view modId = activeModId();
        if (modId.empty()) luaL_error(s, "Layout.update called outside mod load context");
        return LayoutManager::instance().updateAsset(modId, rel);
    };

    sol::stack::push(L, layout);
    return 1;
}

} // namespace cr::mod::api
