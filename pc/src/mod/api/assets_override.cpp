#include "cr/mod/api/assets_override.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/host.hpp"
#include "cr/mod/overrides.hpp"
#include "cr/utility/log.hpp"

#include <cctype>
#include <cstring>
#include <filesystem>
#include <shared_mutex>
#include <string>
#include <unordered_map>

CR_FILENAME_LOGGER();

namespace cr::mod::api {
namespace {

struct OverrideRecord {
    std::string realPath;
    std::string modId;
};

std::shared_mutex s_overrideMutex;
std::unordered_map<std::string, OverrideRecord> s_overrides;

bool isUnder(const std::filesystem::path& path, const std::filesystem::path& root) {
    if (root.empty()) return false;
    std::error_code ec;
    const std::filesystem::path cPath = std::filesystem::weakly_canonical(path, ec);
    if (ec) return false;
    const std::filesystem::path cRoot = std::filesystem::weakly_canonical(root, ec);
    if (ec) return false;
    std::string pathStr = cPath.generic_string();
    std::string rootStr = cRoot.generic_string();
    if (!rootStr.empty() && rootStr.back() != '/')
        rootStr += '/';
    return pathStr.size() >= rootStr.size() && pathStr.compare(0, rootStr.size(), rootStr) == 0;
}

std::string resolveReal(const char* realPath) {
    std::string raw = realPath ? realPath : "";
    for (char& c : raw) if (c == '\\') c = '/';
    if (raw.empty()) return {};

    const std::filesystem::path p(raw);
    std::filesystem::path candidate;
    std::error_code ec;

    if (p.is_absolute()) {
        candidate = p;
    } else {
        const std::filesystem::path modsRel = host().modsRoot() / p;
        if (std::filesystem::exists(modsRel, ec)) {
            candidate = modsRel;
        } else {
            const std::string_view modId = activeModId();
            if (!modId.empty()) {
                const std::filesystem::path modRel = host().modDir(modId) / p;
                if (std::filesystem::exists(modRel, ec))
                    candidate = modRel;
            }
        }
        if (candidate.empty())
            candidate = modsRel;
    }

    if (!std::filesystem::exists(candidate, ec) || !std::filesystem::is_regular_file(candidate, ec))
        return {};

    const std::filesystem::path modsRoot = host().modsRoot();
    if (isUnder(candidate, modsRoot))
        return std::filesystem::weakly_canonical(candidate, ec).string();

    const std::string_view modId = activeModId();
    if (!modId.empty()) {
        const std::filesystem::path modDir = host().modDir(modId);
        if (!modDir.empty() && isUnder(candidate, modDir))
            return std::filesystem::weakly_canonical(candidate, ec).string();

        const std::filesystem::path storeDir = host().storeRoot() / std::string(modId);
        if (!host().storeRoot().empty() && isUnder(candidate, storeDir))
            return std::filesystem::weakly_canonical(candidate, ec).string();
    }

    LOG_WARN("assets-override: path '{}' escapes mod root, rejected", raw);
    return {};
}

} // namespace

AssetsOverrideManager &AssetsOverrideManager::instance() {
    static AssetsOverrideManager s_instance;
    return s_instance;
}

bool AssetsOverrideManager::setOverride(const char* virtualPath, const char* realPath) {
    const std::string key = normalizeVirtualPath(virtualPath ? virtualPath : "");
    if (key.empty() || !realPath || !realPath[0]) return false;
    const std::string resolved = resolveReal(realPath);
    std::error_code ec;
    if (resolved.empty() || !std::filesystem::exists(resolved, ec)) {
        LOG_WARN("assets-override: set '{}' rejected: file not found or invalid '{}'", key, realPath);
        return false;
    }
    {
        std::unique_lock<std::shared_mutex> lock(s_overrideMutex);
        s_overrides[key] = OverrideRecord{resolved, std::string(activeModId())};
    }
    overrides::invalidate();
    return true;
}

bool AssetsOverrideManager::clearOverride(const char* virtualPath) {
    const std::string key = normalizeVirtualPath(virtualPath ? virtualPath : "");
    if (key.empty()) return false;
    bool removed = false;
    {
        std::unique_lock<std::shared_mutex> lock(s_overrideMutex);
        removed = s_overrides.erase(key) != 0;
    }
    if (removed) {
        overrides::invalidate();
    }
    return removed;
}

std::vector<std::tuple<std::string, std::string, std::string>> AssetsOverrideManager::snapshot() {
    std::shared_lock<std::shared_mutex> lock(s_overrideMutex);
    std::vector<std::tuple<std::string, std::string, std::string>> out;
    out.reserve(s_overrides.size());
    for (const auto& [key, record] : s_overrides)
        out.emplace_back(key, record.realPath, record.modId);
    return out;
}

bool AssetsOverrideManager::lookup(const char* virtualPath, char* outPath, unsigned outSize) {
    if (!virtualPath || !virtualPath[0] || !outPath || outSize == 0) return false;
    const std::string key = normalizeVirtualPath(virtualPath);
    std::shared_lock<std::shared_mutex> lock(s_overrideMutex);
    auto it = s_overrides.find(key);
    if (it == s_overrides.end()) return false;
    std::strncpy(outPath, it->second.realPath.c_str(), outSize - 1);
    outPath[outSize - 1] = 0;
    return true;
}

void AssetsOverrideManager::clearAll() {
    std::unique_lock<std::shared_mutex> lock(s_overrideMutex);
    s_overrides.clear();
    overrides::invalidate();
}

void AssetsOverrideManager::releaseMod(std::string_view modId) {
    if (modId.empty()) return;
    bool removed = false;
    {
        std::unique_lock<std::shared_mutex> lock(s_overrideMutex);
        for (auto it = s_overrides.begin(); it != s_overrides.end();) {
            if (it->second.modId == modId) {
                it = s_overrides.erase(it);
                removed = true;
            } else {
                ++it;
            }
        }
    }
    if (removed) {
        overrides::invalidate();
    }
}

} // namespace cr::mod::api
