#include "cr/mod/api/res_redirect.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/overrides.hpp"
#include "d/d_com_inf_game.h"
#include "SSystem/SComponent/c_phase.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" {
extern void* (*g_crResRedirectHook)(const char*, int);
}

namespace cr::mod::api {
namespace {

struct RedirectKey {
    std::string arc;
    int index = -1;

    bool operator==(const RedirectKey& other) const {
        return index == other.index && arc == other.arc;
    }
};

struct RedirectKeyHash {
    size_t operator()(const RedirectKey& k) const {
        return std::hash<std::string>{}(k.arc) ^ (std::hash<int>{}(k.index) << 1);
    }
};

struct RedirectEntry {
    std::string dstArc;
    int dstIndex = -1;
    std::string srcArc;
    int srcIndex = -1;
    std::string modId;
    request_of_phase_process_class phase{};
    bool loaded = false;
    bool failed = false;

    ~RedirectEntry() {
        if (loaded) {
            dComIfG_resDelete(&phase, srcArc.c_str());
        }
    }
};

std::vector<std::unique_ptr<RedirectEntry>> s_redirects;
std::unordered_map<RedirectKey, RedirectEntry*, RedirectKeyHash> s_redirectMap;
bool s_resolving = false;

RedirectKey makeKey(const char* arc, int index) {
    RedirectKey k;
    k.arc = normalizeVirtualPath(arc ? arc : "");
    k.index = index;
    return k;
}

void rebuildRedirectMap() {
    s_redirectMap.clear();
    for (const auto& r : s_redirects) {
        s_redirectMap[makeKey(r->dstArc.c_str(), r->dstIndex)] = r.get();
    }
}

RedirectEntry* findRedirect(const char* arc, int index) {
    if (!arc || s_redirectMap.empty()) return nullptr;
    auto it = s_redirectMap.find(makeKey(arc, index));
    return (it != s_redirectMap.end()) ? it->second : nullptr;
}

void* onGetResHook(const char* arcName, int index) {
    return ResRedirectManager::instance().onGetRes(arcName, index);
}

} // namespace

ResRedirectManager &ResRedirectManager::instance() {
    static ResRedirectManager s_instance;
    return s_instance;
}

void ResRedirectManager::install() {
    g_crResRedirectHook = onGetResHook;
}

void ResRedirectManager::update() {
    for (const auto& r : s_redirects) {
        if (r->loaded || r->failed) continue;
        s_resolving = true;
        int phase = dComIfG_resLoad(&r->phase, r->srcArc.c_str());
        s_resolving = false;
        if (phase == cPhs_COMPLEATE_e) {
            r->loaded = true;
        } else if (phase == cPhs_ERROR_e) {
            r->failed = true;
        }
    }
}

void ResRedirectManager::shutdown() {
    clearAll();
}

void ResRedirectManager::clearAll() {
    s_redirects.clear();
    s_redirectMap.clear();
}

bool ResRedirectManager::set(const char* dstArc, int dstIndex, const char* srcArc, int srcIndex) {
    if (!dstArc || !dstArc[0] || !srcArc || !srcArc[0]) return false;
    if (dstIndex < 0 || srcIndex < 0) return false;

    RedirectEntry* existing = findRedirect(dstArc, dstIndex);
    if (existing) {
        if (normalizeVirtualPath(existing->srcArc) == normalizeVirtualPath(srcArc) && existing->srcIndex == srcIndex)
            return true;
        clear(dstArc, dstIndex);
    }

    auto r = std::make_unique<RedirectEntry>();
    r->dstArc = dstArc;
    r->dstIndex = dstIndex;
    r->srcArc = srcArc;
    r->srcIndex = srcIndex;
    r->modId = std::string(activeModId());
    s_redirects.push_back(std::move(r));
    rebuildRedirectMap();
    return true;
}

bool ResRedirectManager::clear(const char* dstArc, int dstIndex) {
    const std::string normDst = normalizeVirtualPath(dstArc ? dstArc : "");
    for (size_t i = 0; i < s_redirects.size(); ++i) {
        if (s_redirects[i]->dstIndex == dstIndex && normalizeVirtualPath(s_redirects[i]->dstArc) == normDst) {
            s_redirects.erase(s_redirects.begin() + i);
            rebuildRedirectMap();
            return true;
        }
    }
    return false;
}

bool ResRedirectManager::ready(const char* dstArc, int dstIndex) {
    RedirectEntry* r = findRedirect(dstArc, dstIndex);
    return r != nullptr && r->loaded;
}

void ResRedirectManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    const size_t before = s_redirects.size();
    std::erase_if(s_redirects, [modId](const std::unique_ptr<RedirectEntry>& r) {
        return r->modId == modId;
    });
    if (s_redirects.size() != before) {
        rebuildRedirectMap();
    }
}

void* ResRedirectManager::onGetRes(const char* arcName, int index) {
    if (s_redirectMap.empty() || s_resolving || !arcName) return nullptr;
    RedirectEntry* r = findRedirect(arcName, index);
    if (!r || !r->loaded) return nullptr;

    s_resolving = true;
    void* res = dComIfG_getObjectRes(r->srcArc.c_str(), r->srcIndex);
    s_resolving = false;
    return res;
}

} // namespace cr::mod::api
