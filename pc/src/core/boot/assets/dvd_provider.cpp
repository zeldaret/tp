#include "cr/boot/assets/dvd_provider.hpp"
#include "cr/boot/assets/setup.hpp"
#include "cr/utility/log.hpp"

#include <dolphin/dvd.h>
#include <rainfall/dvd_hook.hpp>
#include <rainfall/utility/helpers.hpp>
#include "gcesfa/gcesfa.hpp"
#include <siphon.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

CR_FILENAME_LOGGER();

namespace {

struct DiscEntry {
    int index = -1;
    uint32_t size = 0;
    bool isDir = false;
};

struct DvdHandle {
    enum class Kind {
        Memory,
        DiscStream,
        FileStream,
    };

    Kind kind = Kind::Memory;
    std::vector<uint8_t> buffer;
    int discIndex = -1;
    uint32_t discSize = 0;
    FILE* file = nullptr;
};

SiphonDisc* s_disc = nullptr;
std::mutex s_discMutex;
std::unordered_map<std::string, DiscEntry> s_discEntries;
std::unordered_map<std::string, std::vector<std::pair<std::string, bool>>> s_discDirs;
std::filesystem::path s_extractedRoot;
bool s_mounted = false;

std::string resolveExtractedPath(const char* path) {
    if (!s_extractedRoot.empty() && path) {
        std::string rel(path);
        while (!rel.empty() && (rel.front() == '/' || rel.front() == '\\')) {
            rel.erase(rel.begin());
        }
        const auto direct = s_extractedRoot / rel;
        std::error_code ec;
        if (std::filesystem::exists(direct, ec) && !ec) {
            return direct.string();
        }
        const auto filesSub = s_extractedRoot / "files" / rel;
        if (std::filesystem::exists(filesSub, ec) && !ec) {
            return filesSub.string();
        }
        return direct.string();
    }
    return rainfall::utils::getFullPath(path);
}

std::string cleanPath(const char* raw, bool lowercase) {
    if (!raw) return {};
    std::string out(raw);
    std::replace(out.begin(), out.end(), '\\', '/');
    while (!out.empty() && out.front() == '/') out.erase(out.begin());
    while (!out.empty() && out.back() == '/') out.pop_back();
    if (lowercase) {
        std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
    }
    return out;
}

std::string normalizePath(const char* raw) {
    return cleanPath(raw, true);
}

bool slurpFile(const std::filesystem::path& path, std::vector<uint8_t>& out) {
    FILE* fp = std::fopen(path.string().c_str(), "rb");
    if (!fp) return false;
    std::fseek(fp, 0, SEEK_END);
    const long sz = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (sz < 0) {
        std::fclose(fp);
        return false;
    }
    out.resize(static_cast<size_t>(sz));
    const bool ok = (sz == 0) || (std::fread(out.data(), 1, out.size(), fp) == out.size());
    std::fclose(fp);
    if (!ok) out.clear();
    return ok;
}

bool makeMemoryHandle(const std::filesystem::path& fsPath, std::vector<uint8_t>&& data, void** outHandle, u32* outLength) {
    try {
        gcesfa::TryInMemorySwap(cr::assets::registry, fsPath, data);
    } catch (const std::exception& e) {
        LOG_ERROR("In-memory swap failed for '{}': {}", fsPath.string(), e.what());
        return false;
    }

    auto* handle = new DvdHandle();
    handle->kind = DvdHandle::Kind::Memory;
    handle->buffer = std::move(data);
    *outHandle = handle;
    *outLength = static_cast<u32>(handle->buffer.size());
    return true;
}

bool discExists(const char* path) {
    const std::string key = normalizePath(path);
    auto it = s_discEntries.find(key);
    return it != s_discEntries.end() && !it->second.isDir;
}

bool discOpenFile(const char* path, void** outHandle, u32* outLength) {
    const std::string key = normalizePath(path);
    auto it = s_discEntries.find(key);
    if (it == s_discEntries.end() || it->second.isDir) {
        return false;
    }

    const DiscEntry& entry = it->second;
    const std::filesystem::path fsPath(key);

    if (!gcesfa::IdentifyFormat(cr::assets::registry, fsPath).empty()) {
        std::vector<uint8_t> data(entry.size);
        {
            std::lock_guard<std::mutex> lock(s_discMutex);
            if (entry.size > 0 && siphon_disc_read_range(s_disc, entry.index, 0, data.data(), entry.size) != SIPHON_OK) {
                LOG_ERROR("Failed to read '{}' from disc image", key);
                return false;
            }
        }

        return makeMemoryHandle(fsPath, std::move(data), outHandle, outLength);
    }

    auto* handle = new DvdHandle();
    handle->kind = DvdHandle::Kind::DiscStream;
    handle->discIndex = entry.index;
    handle->discSize = entry.size;
    *outHandle = handle;
    *outLength = entry.size;
    return true;
}

s32 handleReadFile(void* rawHandle, void* buffer, s32 length, s32 offset) {
    if (!rawHandle || !buffer || length < 0 || offset < 0) {
        return -1;
    }

    auto* handle = static_cast<DvdHandle*>(rawHandle);
    const size_t uOffset = static_cast<size_t>(offset);
    const size_t uLength = static_cast<size_t>(length);

    switch (handle->kind) {
        case DvdHandle::Kind::Memory: {
            if (uOffset >= handle->buffer.size()) return 0;
            const size_t avail = std::min(uLength, handle->buffer.size() - uOffset);
            std::memcpy(buffer, handle->buffer.data() + uOffset, avail);
            return static_cast<s32>(avail);
        }
        case DvdHandle::Kind::DiscStream: {
            if (uOffset >= handle->discSize) return 0;
            const size_t avail = std::min(uLength, static_cast<size_t>(handle->discSize) - uOffset);
            std::lock_guard<std::mutex> lock(s_discMutex);
            if (siphon_disc_read_range(s_disc, handle->discIndex, uOffset, buffer, avail) != SIPHON_OK) {
                return -1;
            }
            return static_cast<s32>(avail);
        }
        case DvdHandle::Kind::FileStream: {
            if (!handle->file) return -1;
            std::fseek(handle->file, offset, SEEK_SET);
            return static_cast<s32>(std::fread(buffer, 1, uLength, handle->file));
        }
    }
    return -1;
}

void handleCloseFile(void* rawHandle) {
    if (!rawHandle) return;
    auto* handle = static_cast<DvdHandle*>(rawHandle);
    if (handle->kind == DvdHandle::Kind::FileStream && handle->file) {
        std::fclose(handle->file);
        handle->file = nullptr;
    }
    delete handle;
}

bool discListDir(const char* dirName, std::vector<std::pair<std::string, bool>>& outEntries) {
    const std::string key = normalizePath(dirName);
    auto it = s_discDirs.find(key);
    if (it == s_discDirs.end()) {
        return false;
    }
    outEntries = it->second;
    return true;
}

bool extractedExists(const char* path) {
    const std::string fullPath = resolveExtractedPath(path);
    std::error_code ec;
    return std::filesystem::is_regular_file(fullPath, ec) && !ec;
}

bool extractedOpenFile(const char* path, void** outHandle, u32* outLength) {
    const std::string fullPath = resolveExtractedPath(path);
    const std::filesystem::path fsPath(fullPath);

    if (!gcesfa::IdentifyFormat(cr::assets::registry, fsPath).empty()) {
        std::vector<uint8_t> data;
        if (!slurpFile(fsPath, data)) return false;
        return makeMemoryHandle(fsPath, std::move(data), outHandle, outLength);
    }

    FILE* fp = std::fopen(fullPath.c_str(), "rb");
    if (!fp) return false;
    std::fseek(fp, 0, SEEK_END);
    const long size = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (size < 0) {
        std::fclose(fp);
        return false;
    }

    auto* handle = new DvdHandle();
    handle->kind = DvdHandle::Kind::FileStream;
    handle->file = fp;
    *outHandle = handle;
    *outLength = static_cast<u32>(size);
    return true;
}

const rainfall::DvdFileHook kDiscHook = {
    discExists,
    discOpenFile,
    handleReadFile,
    handleCloseFile,
    discListDir,
};

const rainfall::DvdFileHook kExtractedHook = {
    extractedExists,
    extractedOpenFile,
    handleReadFile,
    handleCloseFile,
    nullptr,
};

} // namespace

bool cr::assets::dvd::mountDiscImage(const std::string& isoPath) {
    unmount();

    if (siphon_disc_open(isoPath.c_str(), &s_disc) != SIPHON_OK || !s_disc) {
        LOG_ERROR("Failed to mount disc image: {}", isoPath);
        return false;
    }

    siphon_disc_list(s_disc, [](void*, int index, const char* rawPath, size_t size, int isDir) {
        if (!rawPath) return;
        const std::string key = normalizePath(rawPath);
        if (key.empty()) return;

        s_discEntries[key] = DiscEntry{index, static_cast<uint32_t>(size), isDir != 0};

        const std::string orig = cleanPath(rawPath, false);
        const auto slash = orig.rfind('/');
        const std::string parentKey = (slash == std::string::npos) ? "" : normalizePath(orig.substr(0, slash).c_str());
        const std::string leafName = (slash == std::string::npos) ? orig : orig.substr(slash + 1);
        s_discDirs[parentKey].emplace_back(leafName, isDir != 0);
    }, nullptr);

    rainfall::setDvdFileHook(&kDiscHook);
    s_mounted = true;
    LOG_INFO("Mounted disc image '{}' ({} entries) for on-demand asset swapping.", isoPath, s_discEntries.size());
    return true;
}

void cr::assets::dvd::mountExtractedUnswapped(const std::filesystem::path& rootOverride) {
    unmount();
    s_extractedRoot = rootOverride;
    rainfall::setDvdFileHook(&kExtractedHook);
    s_mounted = true;
    LOG_INFO("Enabled on-demand asset swapping for extracted game data.");
}

void cr::assets::dvd::unmount() {
    rainfall::setDvdFileHook(nullptr);
    {
        std::lock_guard<std::mutex> lock(s_discMutex);
        if (s_disc) {
            siphon_disc_close(s_disc);
            s_disc = nullptr;
        }
    }
    s_discEntries.clear();
    s_discDirs.clear();
    s_extractedRoot.clear();
    s_mounted = false;
}

bool cr::assets::dvd::isMounted() {
    return s_mounted;
}

bool cr::assets::dvd::readBootHeader(void* out, size_t size) {
    if (!out || size == 0 || !s_mounted) return false;

    if (s_disc) {
        void* raw = nullptr;
        size_t sz = 0;
        {
            std::lock_guard<std::mutex> lock(s_discMutex);
            if (siphon_disc_read(s_disc, "sys/boot.bin", &raw, &sz) != SIPHON_OK || !raw) {
                return false;
            }
        }
        const bool ok = (sz >= size);
        if (ok) std::memcpy(out, raw, size);
        std::free(raw);
        return ok;
    }

    if (!s_extractedRoot.empty()) {
        const auto bootPath = s_extractedRoot / "sys" / "boot.bin";
        FILE* fp = std::fopen(bootPath.string().c_str(), "rb");
        if (!fp) return false;
        const size_t n = std::fread(out, 1, size, fp);
        std::fclose(fp);
        return n == size;
    }

    return false;
}

bool cr::assets::dvd::readRawFile(const std::string& relPath, std::vector<uint8_t>& out) {
    if (!s_mounted || relPath.empty()) return false;

    if (s_disc) {
        std::string norm = normalizePath(relPath.c_str());
        if (norm.rfind("sys/", 0) == 0) {
            void* raw = nullptr;
            size_t sz = 0;
            {
                std::lock_guard<std::mutex> lock(s_discMutex);
                if (siphon_disc_read(s_disc, norm.c_str(), &raw, &sz) != SIPHON_OK || !raw) {
                    return false;
                }
            }
            out.assign(static_cast<const uint8_t*>(raw), static_cast<const uint8_t*>(raw) + sz);
            std::free(raw);
            return true;
        }

        if (norm.rfind("files/", 0) == 0) {
            norm = norm.substr(6);
        }
        auto it = s_discEntries.find(norm);
        if (it == s_discEntries.end() || it->second.isDir) {
            return false;
        }
        out.resize(it->second.size);
        std::lock_guard<std::mutex> lock(s_discMutex);
        if (it->second.size > 0 && siphon_disc_read_range(s_disc, it->second.index, 0, out.data(), it->second.size) != SIPHON_OK) {
            out.clear();
            return false;
        }
        return true;
    }

    if (!s_extractedRoot.empty()) {
        return slurpFile(s_extractedRoot / relPath, out);
    }

    return false;
}
