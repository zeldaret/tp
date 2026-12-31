/**
 * mDo_dvd_thread_pc.cpp
 *
 * PC implementation of the DVD threading system.
 * File loads may run on background threads; archive mounts run synchronously
 * because JKRArchive/JKRFileLoader shared state is not thread-safe.
 */

#include <algorithm>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "cr/core/paths.hpp"
#if PC_MOD
#include "cr/mod/api/stage.hpp"
#endif
#include "cr/boot/assets/dvd_provider.hpp"
#include "cr/mod/overrides.hpp"
#include "cr/utility/log.hpp"

#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "dolphin/types.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"

#include "rainfall/utility/helpers.hpp"

CR_FILENAME_LOGGER();

extern "C" const char* DVDGetRoot();

static void convertGamePathForDvd(char* pcPath, size_t size, const char* gamePath) {
    const char* root = DVDGetRoot();
    if (gamePath[0] == '/') {
        snprintf(pcPath, size, "%s/files%s", root, gamePath);
    } else {
        snprintf(pcPath, size, "%s/files/%s", root, gamePath);
    }
#ifdef _WIN32
    for (char* p = pcPath; *p; p++) {
        if (*p == '/')
            *p = '\\';
    }
#else
    const std::string diskPath = rainfall::utils::normalizePathCasing(pcPath);
    snprintf(pcPath, size, "%s", diskPath.c_str());
#endif
}

static std::string fallbackJpcPath(const std::string& path) {
    static const char kPrimary[] = "common.jpc"; // GC file
    static const char kFallback[] = "common-r.jpc"; // Wii file
    const size_t primaryLen = sizeof(kPrimary) - 1;

    if (path.size() >= primaryLen &&
        path.compare(path.size() - primaryLen, primaryLen, kPrimary) == 0) {
        return path.substr(0, path.size() - primaryLen) + kFallback;
    }
    return {};
}

static FILE* openGameFileWithFallback(const std::string& pcPath) {
    FILE* fp = pc_fopen(pcPath.c_str(), "rb");
    if (fp)
        return fp;

    const std::string alt = fallbackJpcPath(pcPath);
    if (!alt.empty()) {
        return pc_fopen(alt.c_str(), "rb");
    }

    return nullptr;
}

static std::string resolveCustomStagePath(const char* path) {
#if PC_MOD
    if (!path)
        return {};
    std::string_view p(path);
    constexpr std::string_view kStagePrefix = "/res/Stage/";
    if (!p.starts_with(kStagePrefix))
        return {};

    std::string_view rest = p.substr(kStagePrefix.size());
    auto slashPos = rest.find('/');
    if (slashPos == std::string_view::npos)
        return {};

    std::string_view stageName = rest.substr(0, slashPos);
    const auto* def = cr::mod::api::StageManager::instance().findStage(stageName);
    if (!def || def->arcPath.empty())
        return {};

    std::string customPath = def->arcPath;
    if (customPath.back() != '/')
        customPath += '/';
    customPath += std::string(rest.substr(slashPos + 1));
    return customPath;
#else
    return {};
#endif
}

// Heaps are sized for the stock archives, a mod can use an archive that is bigger than the stock one
// so we allow it to outgrow the base heap
static void* allocModArchive(JKRHeap*& target, u32 size, const char* path) {
    JKRHeap* candidates[] = {
        target,
        (JKRHeap*)mDoExt_getArchiveHeap(),
        (JKRHeap*)mDoExt_getGameHeap(),
        JKRGetSystemHeap(),
    };
    for (JKRHeap* candidate : candidates) {
        if (!candidate)
            continue;
        void* buffer = JKRAllocFromHeap(candidate, size, 32);
        if (!buffer)
            continue;
        if (candidate != target) {
            LOG_WARN("modded archive {} ({} bytes) does not fit its heap ({} bytes free, largest block {}), using another heap",
                     path, size, target->getTotalFreeSize(), target->getFreeSize());
            target = candidate;
        }
        return buffer;
    }
    return nullptr;
}

static JKRArchive* mountOverrideArchive(const char* path, JKRHeap* heap) {
    const cr::mod::overrides::Bytes bytes = cr::mod::overrides::load(path ? path : "");
    if (!bytes || bytes->size() < 0x40)
        return nullptr;

    JKRHeap* target = heap ? heap : JKRGetCurrentHeap();
    void* buffer = allocModArchive(target, (u32)bytes->size(), path);
    if (!buffer) {
        LOG_WARN("no room for the modded archive {} ({} bytes) in any heap, mounting the original", path, bytes->size());
        return nullptr;
    }
    memcpy(buffer, bytes->data(), bytes->size());

    JKRMemArchive* archive =
        JKR_NEW_ARGS(target, 4) JKRMemArchive(buffer, (u32)bytes->size(), JKRMEMBREAK_FLAG_UNKNOWN1);
    if (!archive) {
        JKRFreeToHeap(target, buffer);
        return nullptr;
    }
    if (!archive->isMounted()) {
        JKR_DELETE(archive);
        JKRFreeToHeap(target, buffer);
        return nullptr;
    }
    return archive;
}

static JKRArchive* mountGameArchive(const char* path, JKRHeap* heap) {
    if (!heap)
        heap = (JKRHeap*)mDoExt_getArchiveHeap();

    const std::string customPath = resolveCustomStagePath(path);
    if (!customPath.empty()) {
        if (JKRArchive* archive = mountOverrideArchive(customPath.c_str(), heap))
            return archive;
        if (JKRArchive* archive = JKRArchive::mount(customPath.c_str(), JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_HEAD))
            return archive;
    }
    if (JKRArchive* archive = mountOverrideArchive(path, heap))
        return archive;
    return JKRArchive::mount(path, JKRArchive::MOUNT_MEM, heap, JKRArchive::MOUNT_DIRECTION_HEAD);
}

static std::mutex s_threadMapMutex;
static std::unordered_map<void*, std::thread> s_bgThreads;

static void registerBgThread(void* cmd, std::thread&& t) {
    std::lock_guard<std::mutex> lock(s_threadMapMutex);
    s_bgThreads[cmd] = std::move(t);
}

static void waitForBgThread(void* cmd) {
    std::lock_guard<std::mutex> lock(s_threadMapMutex);
    auto it = s_bgThreads.find(cmd);
    if (it != s_bgThreads.end()) {
        if (it->second.joinable())
            it->second.join();
        s_bgThreads.erase(it);
    }
}

static std::vector<mDoDvdThd_command_c*> s_pendingCommands;

static void removePendingCommand(mDoDvdThd_command_c* cmd) {
    s_pendingCommands.erase(std::remove(s_pendingCommands.begin(), s_pendingCommands.end(), cmd),
                            s_pendingCommands.end());
}

// =============================================================================
// mDoDvdThd_command_c
// =============================================================================

mDoDvdThd_command_c::mDoDvdThd_command_c() : mIsDone(false) {}
mDoDvdThd_command_c::~mDoDvdThd_command_c() {}

// =============================================================================
// mDoDvdThd_toMainRam_c
// =============================================================================

mDoDvdThd_toMainRam_c::mDoDvdThd_toMainRam_c(u8 dir) : mDoDvdThd_command_c() {
    mMountDirection = dir;
    mEntryNum = -1;
    mData = nullptr;
    mDataSize = 0;
    mHeap = nullptr;
}

mDoDvdThd_toMainRam_c::~mDoDvdThd_toMainRam_c() {
    waitForBgThread(this);
}

s32 mDoDvdThd_toMainRam_c::execute() {
    mIsDone = true;
    return 1;
}

mDoDvdThd_toMainRam_c* mDoDvdThd_toMainRam_c::create(const char* path, unsigned char param,
                                                     JKRHeap* heap) {
    mDoDvdThd_toMainRam_c* cmd = JKR_NEW mDoDvdThd_toMainRam_c(param);
    cmd->mHeap = heap;

    char pcPath[512];
    convertGamePathForDvd(pcPath, sizeof(pcPath), path);
    std::string pathStr(pcPath);
    cr::mod::overrides::Bytes modded = cr::mod::overrides::load(path ? path : "");

    if (!modded) {
        const std::string customPath = resolveCustomStagePath(path);
        if (!customPath.empty()) {
            modded = cr::mod::overrides::load(customPath);
            if (!modded) {
                char customPcPath[512];
                convertGamePathForDvd(customPcPath, sizeof(customPcPath), customPath.c_str());
                pathStr = customPcPath;
            }
        }
    }

    const std::string rawPath = path ? path : "";
    std::thread t([cmd, pathStr, rawPath, modded]() {
        JKRHeap* heap = cmd->mHeap ? cmd->mHeap : (JKRHeap*)mDoExt_getArchiveHeap();
        bool loaded = false;

        if (modded) {
            cmd->mDataSize = (s32)modded->size();
            cmd->mData = JKRAllocFromHeap(heap, cmd->mDataSize, 32);
            if (cmd->mData)
                memcpy(cmd->mData, modded->data(), modded->size());
            loaded = true;
        } else if (cr::assets::dvd::isMounted()) {
            DVDFileInfo fi{};
            bool opened = DVDOpen(rawPath.c_str(), &fi);
            if (!opened) {
                const std::string alt = fallbackJpcPath(rawPath);
                if (!alt.empty()) {
                    opened = DVDOpen(alt.c_str(), &fi);
                }
            }
            if (opened) {
                cmd->mDataSize = static_cast<s32>(fi.length);
                cmd->mData = JKRAllocFromHeap(heap, cmd->mDataSize, 32);
                if (cmd->mData && cmd->mDataSize > 0) {
                    DVDReadPrio(&fi, cmd->mData, cmd->mDataSize, 0, 2);
                }
                DVDClose(&fi);
                loaded = true;
            }
        } else if (FILE* fp = openGameFileWithFallback(pathStr)) {
            fseek(fp, 0, SEEK_END);
            cmd->mDataSize = ftell(fp);
            fseek(fp, 0, SEEK_SET);

            cmd->mData = JKRAllocFromHeap(heap, cmd->mDataSize, 32);
            if (cmd->mData) {
                fread(cmd->mData, 1, cmd->mDataSize, fp);
            }
            fclose(fp);
            loaded = true;
        }

        if (!loaded) {
            printf("[mDoDvdThd] WARNING: Could not load: %s (using empty data)\n",
                   cr::assets::dvd::isMounted() ? rawPath.c_str() : pathStr.c_str());
            cmd->mData = JKRAllocFromHeap(heap, 256, 32);
            if (cmd->mData)
                memset(cmd->mData, 0, 256);
            cmd->mDataSize = 256;
        }

        cmd->mIsDone = true;
    });

    registerBgThread(cmd, std::move(t));
    return cmd;
}

// =============================================================================
// mDoDvdThd_mountArchive_c
// =============================================================================

mDoDvdThd_mountArchive_c::mDoDvdThd_mountArchive_c(u8 dir) : mDoDvdThd_command_c() {
    mMountDirection = dir;
    mEntryNumber = -1;
    mArchive = nullptr;
    mHeap = nullptr;
}

mDoDvdThd_mountArchive_c::~mDoDvdThd_mountArchive_c() {
    removePendingCommand(this);
    waitForBgThread(this);
}

s32 mDoDvdThd_mountArchive_c::execute() {
    mIsDone = true;
    return 1;
}

mDoDvdThd_mountArchive_c* mDoDvdThd_mountArchive_c::create(const char* path, unsigned char param,
                                                           JKRHeap* heap) {
    mDoDvdThd_mountArchive_c* cmd = JKR_NEW mDoDvdThd_mountArchive_c(param);
    cmd->mHeap = heap;

    cmd->mArchive = (JKRMemArchive*)mountGameArchive(path, heap);
    if (!cmd->mArchive) {
        printf("[mDoDvdThd] WARNING: Could not mount: %s\n", path);
    }

    s_pendingCommands.push_back(cmd);
    return cmd;
}

// =============================================================================
// mDoDvdThd_mountXArchive_c
// =============================================================================

mDoDvdThd_mountXArchive_c::mDoDvdThd_mountXArchive_c(u8 dir, JKRArchive::EMountMode mode)
    : mDoDvdThd_command_c() {
    mMountDirection = dir;
    mEntryNum = -1;
    mArchive = nullptr;
    mMountMode = mode;
    mHeap = nullptr;
}

mDoDvdThd_mountXArchive_c::~mDoDvdThd_mountXArchive_c() {
    waitForBgThread(this);
}

s32 mDoDvdThd_mountXArchive_c::execute() {
    mIsDone = true;
    return 1;
}

mDoDvdThd_mountXArchive_c* mDoDvdThd_mountXArchive_c::create(const char* path, unsigned char param,
                                                             JKRArchive::EMountMode mode,
                                                             JKRHeap* heap) {
    mDoDvdThd_mountXArchive_c* cmd = JKR_NEW mDoDvdThd_mountXArchive_c(param, mode);
    cmd->mHeap = heap;

    cmd->mArchive = mountGameArchive(path, heap);
    if (!cmd->mArchive) {
        printf("[mDoDvdThd] WARNING: Could not mount X: %s\n", path);
    }

    cmd->mIsDone = true;
    return cmd;
}

// =============================================================================
// mDoDvdThd_callback_c
// =============================================================================

mDoDvdThd_callback_c::mDoDvdThd_callback_c(mDoDvdThd_callback_func func, void* data)
    : mDoDvdThd_command_c() {
    mFunction = func;
    mData = data;
    mResult = nullptr;
}

mDoDvdThd_callback_c::~mDoDvdThd_callback_c() {}

s32 mDoDvdThd_callback_c::execute() {
    if (mFunction) {
        mResult = mFunction(mData);
    }
    mIsDone = true;
    return 1;
}

mDoDvdThd_callback_c* mDoDvdThd_callback_c::create(mDoDvdThd_callback_func func, void* data) {
    mDoDvdThd_callback_c* cmd = JKR_NEW mDoDvdThd_callback_c(func, data);
    cmd->execute();
    return cmd;
}

// =============================================================================
// mDoDvdThd_param_c
// =============================================================================

void mDoDvdThd_param_c::kick() {}
s32 mDoDvdThd_param_c::waitForKick() {
    return 0;
}
mDoDvdThd_command_c* mDoDvdThd_param_c::getFirstCommand() {
    return nullptr;
}
void mDoDvdThd_param_c::addition(mDoDvdThd_command_c* cmd) {
    (void)cmd;
}
void mDoDvdThd_param_c::cut(mDoDvdThd_command_c* cmd) {
    (void)cmd;
}
void mDoDvdThd_param_c::mainLoop() {}

// =============================================================================
// mDoDvdThd
// =============================================================================

u8 mDoDvdThd::verbose = 0;
u8 mDoDvdThd::DVDLogoMode = 0;
bool mDoDvdThd::SyncWidthSound = true;
u8 mDoDvdThd::Report_DVDRead = 0;

s32 mDoDvdThd::main(void* param) {
    (void)param;
    return 0;
}

void mDoDvdThd::create(s32 prio) {
    (void)prio;
}

void mDoDvdThd::suspend() {}

void mDoDvdThd::completePending() {
    std::vector<mDoDvdThd_command_c*> ready;
    ready.swap(s_pendingCommands);
    for (mDoDvdThd_command_c* cmd : ready) {
        cmd->execute();
    }
}
