#include "cr/patching/blo_patcher.hpp"

#include "cr/patching/embedded_blo_patches.hpp"

#include "cr/utility/log.hpp"

#include <reservoir/reservoir.hpp>

#include <exception>
#include <map>
#include <mutex>
#include <string>
#include <tuple>
#include <vector>

CR_FILENAME_LOGGER();

namespace cr::patching {

namespace {

    struct CacheKey {
        std::string name;
        uint32_t size;
        uint64_t hash;

        bool operator<(const CacheKey& rOther) const {
            return std::tie(name, size, hash) < std::tie(rOther.name, rOther.size, rOther.hash);
        }
    };

    struct CacheEntry {
        bool patched;
        std::vector<uint8_t> bytes;
    };

    Reservoir::BloPatches sPatches;
    std::map<CacheKey, CacheEntry> sCache;
    std::mutex sMutex;

    uint64_t hashBytes(const uint8_t* pData, size_t size) {
        uint64_t hash = 0xCBF29CE484222325ULL;
        for (size_t i = 0; i < size; i++) {
            hash = (hash ^ pData[i]) * 0x100000001B3ULL;
        }
        return hash;
    }

}  // namespace

size_t initBloPatches() {
    size_t loaded = 0;

    for (std::string_view embedded : embeddedBloPatches()) {
        try {
            sPatches.add(std::string(embedded));
            loaded++;
        } catch (const std::exception& rError) {
            LOG_ERROR("BLO patch rejected: {}", rError.what());
        }
    }

    LOG_INFO("BLO patches loaded: {}", loaded);
    return loaded;
}

const char* bloSourceName(const char* pResourceName) {
    static thread_local std::string source;
    if (pResourceName == nullptr || sPatches.empty()) {
        return pResourceName;
    }
    source = sPatches.source_name(pResourceName);
    return source.c_str();
}

const void* patchBloResource(const char* pResourceName, const void* pData, uint32_t& rSize) {
    if (pResourceName == nullptr || pData == nullptr || !sPatches.targets(pResourceName)) {
        return pData;
    }

    const uint8_t* pBytes = static_cast<const uint8_t*>(pData);
    const CacheKey key{pResourceName, rSize, hashBytes(pBytes, rSize)};

    std::lock_guard<std::mutex> lock(sMutex);

    auto it = sCache.find(key);
    if (it == sCache.end()) {
        auto result = sPatches.patch(pResourceName, pBytes, rSize);
        CacheEntry entry{result.has_value(), result ? std::move(*result) : std::vector<uint8_t>{}};
        it = sCache.emplace(key, std::move(entry)).first;

        if (it->second.patched) {
            LOG_INFO("Patched BLO resource {}", pResourceName);
        }
    }

    if (!it->second.patched) {
        return pData;
    }

    rSize = static_cast<uint32_t>(it->second.bytes.size());
    return it->second.bytes.data();
}

}  // namespace cr::patching
