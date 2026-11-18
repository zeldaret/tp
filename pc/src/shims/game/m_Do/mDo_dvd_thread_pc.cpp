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

#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "dolphin/types.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"

#include "rainfall/utility/helpers.hpp"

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
    rainfall::utils::normalizePathCasing(pcPath);
#endif
}

static FILE* openGameFileWithFallback(const std::string& pcPath) {
    FILE* fp = pc_fopen(pcPath.c_str(), "rb");
    if (fp)
        return fp;

    static const char kPrimary[] = "common.jpc"; // GC file
    static const char kFallback[] = "common-r.jpc"; // Wii file
    const size_t primaryLen = sizeof(kPrimary) - 1;

    if (pcPath.size() >= primaryLen &&
        pcPath.compare(pcPath.size() - primaryLen, primaryLen, kPrimary) == 0) {
        std::string alt = pcPath.substr(0, pcPath.size() - primaryLen);
        alt += kFallback;
        return pc_fopen(alt.c_str(), "rb");
    }

    return nullptr;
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

    std::thread t([cmd, pathStr]() {
        FILE* fp = openGameFileWithFallback(pathStr);
        if (fp) {
            fseek(fp, 0, SEEK_END);
            cmd->mDataSize = ftell(fp);
            fseek(fp, 0, SEEK_SET);

            JKRHeap* heap = cmd->mHeap ? cmd->mHeap : (JKRHeap*)mDoExt_getArchiveHeap();
            cmd->mData = JKRAllocFromHeap(heap, cmd->mDataSize, 32);

            if (cmd->mData) {
                fread(cmd->mData, 1, cmd->mDataSize, fp);
            }
            fclose(fp);
        } else {
            printf("[mDoDvdThd] WARNING: Could not load: %s (using empty data)\n", pathStr.c_str());
            JKRHeap* heap = cmd->mHeap ? cmd->mHeap : (JKRHeap*)mDoExt_getArchiveHeap();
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

    cmd->mArchive = (JKRMemArchive*)JKRArchive::mount(path, JKRArchive::MOUNT_MEM, heap,
                                                    JKRArchive::MOUNT_DIRECTION_HEAD);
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

    cmd->mArchive = JKRArchive::mount(path, JKRArchive::MOUNT_MEM, heap,
                                    JKRArchive::MOUNT_DIRECTION_HEAD);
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
