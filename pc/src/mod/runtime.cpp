#include "cr/mod/runtime.hpp"

#include "cr/core/paths.hpp"
#include "cr/mod/augment_modules.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/events.hpp"
#include "cr/mod/game_api.hpp"
#include "cr/mod/hooks.hpp"
#include "cr/mod/host.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/mod_ui.hpp"
#include "cr/mod/registry.hpp"
#include "cr/mod/running_mod.hpp"
#include "cr/mod/module.hpp"
#include "cr/mod/timers.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <augment/augment.hpp>
#include <petrichor/petrichor.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <exception>
#include <filesystem>
#include <mutex>
#include <string_view>
#include <system_error>
#include <thread>
#include <unordered_map>
#include <utility>

namespace cr::mod {
    namespace fs = std::filesystem;

    namespace {
        enum class OpType {
            SetEnabled,
            Uninstall,
            Replace,
            SetLoadOrder,
            Reload,
        };

        struct PendingOp {
            OpType type = OpType::Reload;
            std::string id;
            bool enabled = false;
            std::vector<std::string> orderedIds;
            fs::path stagedFile;
            std::string fileName;
        };

        constexpr float kPollIntervalSeconds = 0.5f;

        std::mutex sPendingMutex;
        std::deque<PendingOp> sPending;
        std::vector<std::pair<int, ChangedListener> > sListeners;
        int sNextListenerToken = 1;
        bool sDirty = false;
        bool sReloadScene = false;
        bool sReloadAudio = false;
        bool sPersistNeeded = false;
        bool sInitialized = false;
        bool sGameReady = false;
        bool sShuttingDown = false;
        float sPollAccumulator = 0.0f;

        std::vector<std::string> archiveFormats() {
            return {"crm", "zip"};
        }

        void augmentLog(const char *tag, const char *msg) {
            const char *source = tag ? tag : "augment";
            std::string_view text = msg ? msg : "";
            while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
                text.remove_suffix(1);
            if (text.find("FAILED") != std::string_view::npos || text.find("failed") != std::string_view::npos ||
                text.find("CONFLICT") != std::string_view::npos)
                LOG_ERROR("[{}] {}", source, text);
            else
                LOG_WARN("[{}] {}", source, text);
        }

        template<typename Fn>
        bool callPetrichor(std::string_view what, Fn &&fn) {
            try {
                fn();
                return true;
            } catch (const std::exception &e) {
                LOG_ERROR("petrichor {} failed: {}", what, e.what());
            } catch (...) {
                LOG_ERROR("petrichor {} failed with an unknown exception", what);
            }
            return false;
        }

        void rescanDir() {
            running::StartScope starting;
            callPetrichor("rescan", [] { petrichor_rescan_dir(host(), archiveFormats()); });
        }

        void markDirty() {
            sDirty = true;
        }

        void notifyListeners() {
            const auto listeners = sListeners;
            for (const auto &[token, listener]: listeners) {
                if (listener)
                    listener();
            }
        }

        void persist() {
            registry::saveState();
            sPersistNeeded = false;
        }

        void requestPersist() {
            sPersistNeeded = true;
        }

        void unloadMod(const std::string &id) {
            releaseMod(id);
            callPetrichor("unload of " + id, [&] { petrichor_unload_mod(id.c_str()); });
            releaseMod(id);
            registry::setLoaded(id, false);
        }

        void releaseOrphans() {
            for (const std::string &id: host().enteredMods()) {
                const auto record = registry::find(id);
                if (!record || !record->loaded)
                    releaseMod(id);
            }
        }

        void reloadMod(const std::string &id) {
            running::StartScope starting;
            releaseMod(id);
            callPetrichor("reload of " + id, [&] { petrichor_reload_mod(id.c_str()); });
        }

        std::vector<std::string> afterRescan() {
            std::vector<PetrichorManifest> manifests;
            if (!callPetrichor("mod listing", [&] { manifests = petrichor_get_mods(); }))
                return {};
            std::vector<std::string> added = registry::refresh(manifests);
            for (const std::string &id: added) {
                const auto record = registry::find(id);
                if (!record || record->info.enabled)
                    continue;
                unloadMod(id);
                LOG_INFO("mod {} is disabled and was unloaded after its top-level chunk ran", id);
            }
            releaseOrphans();
            hooks::reprioritize();
            markDirty();
            return added;
        }

        bool sameDirectory(const fs::path &a, const fs::path &b);

        bool isDiscovered(const std::string &id) {
            for (const PetrichorManifest &manifest: petrichor_get_mods()) {
                if (id == manifest.id)
                    return true;
            }
            return false;
        }

        bool hotStart(const registry::Record &record) {
            const fs::path source = record.source;
            if (record.sourceAmbiguous || source.empty() || !sameDirectory(source.parent_path(), host().modsRoot()))
                return false;

            const fs::path hidden = source.parent_path() / ("." + source.filename().string());
            std::error_code ec;
            if (fs::exists(hidden, ec) || fs::is_symlink(hidden, ec))
                return false;

            fs::rename(source, hidden, ec);
            if (ec) {
                LOG_WARN("mod {} could not be started: {}", record.info.id, ec.message());
                return false;
            }

            rescanDir();
            fs::rename(hidden, source, ec);
            if (ec) {
                LOG_ERROR("mod {} could not be restored to {}: {}", record.info.id, source.string(), ec.message());
                return false;
            }
            registry::setLoaded(record.info.id, true);
            rescanDir();
            const bool started = isDiscovered(record.info.id);
            if (!started)
                registry::setLoaded(record.info.id, false);
            return started;
        }

        void applySetEnabled(const std::string &id, bool enabled) {
            const auto record = registry::find(id);
            if (!record) {
                if (registry::findRejected(id))
                    LOG_WARN("set-enabled: {} failed to load and cannot be toggled", id);
                else
                    LOG_WARN("set-enabled: unknown mod {}", id);
                return;
            }

            if (!enabled) {
                unloadMod(id);
                registry::setEnabled(id, false);
                registry::setNeedsRestart(id, false);
                LOG_INFO("mod {} disabled", id);
            } else {
                registry::setEnabled(id, true);
                if (!record->loaded && record->info.kind == Kind::Asset) {
                    registry::setLoaded(id, true);
                    registry::setNeedsRestart(id, false);
                    LOG_INFO("mod {} enabled", id);
                } else if (!record->loaded) {
                    if (hotStart(*record)) {
                        afterRescan();
                        registry::setLoaded(id, true);
                        registry::setNeedsRestart(id, false);
                        LOG_INFO("mod {} enabled", id);
                    } else {
                        registry::setNeedsRestart(id, true);
                        LOG_INFO("mod {} enabled, takes effect after restart", id);
                    }
                } else {
                    registry::setNeedsRestart(id, false);
                }
            }
            std::error_code assetsEc;
            const fs::path overrides = record->dir / "assets" / "overrides";
            if (fs::is_directory(overrides, assetsEc))
                sReloadScene = true;
            for (fs::recursive_directory_iterator it(overrides, assetsEc), end; !assetsEc && it != end;
                 it.increment(assetsEc)) {
                std::string name = it->path().filename().string();
                std::transform(name.begin(), name.end(), name.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (name == "audiores") {
                    sReloadAudio = true;
                    break;
                }
            }
            requestPersist();
            markDirty();
        }

        bool sameDirectory(const fs::path &a, const fs::path &b) {
            std::error_code ecA;
            std::error_code ecB;
            const fs::path canonicalA = fs::weakly_canonical(a, ecA);
            const fs::path canonicalB = fs::weakly_canonical(b, ecB);
            return !ecA && !ecB && canonicalA == canonicalB;
        }

        bool canRemoveSource(const std::string &id, const registry::Record &record) {
            if (record.sourceAmbiguous) {
                LOG_WARN("uninstall: refusing {}, both a .crm and a .zip provide it", id);
                return false;
            }
            if (record.source.empty()) {
                LOG_WARN("uninstall: refusing {}, its source in the mods folder is unknown", id);
                return false;
            }
            if (!sameDirectory(record.source.parent_path(), host().modsRoot())) {
                LOG_WARN("uninstall: refusing {}, {} is not directly inside the mods folder", id,
                         record.source.string());
                return false;
            }
            std::error_code statusEc;
            const fs::file_type sourceType = fs::symlink_status(record.source, statusEc).type();
            if (statusEc || (sourceType != fs::file_type::regular && sourceType != fs::file_type::directory)) {
                LOG_WARN("uninstall: refusing {}, {} is not a plain file or folder", id, record.source.string());
                return false;
            }
            return true;
        }

        void uninstallRejected(const std::string &id, const registry::Record &record) {
            if (!canRemoveSource(id, record))
                return;

            std::error_code ec;
            fs::remove_all(record.source, ec);
            if (ec) {
                LOG_ERROR("uninstall: could not remove {}: {}", record.source.string(), ec.message());
                return;
            }
            if (record.archive) {
                std::error_code extractEc;
                fs::remove_all(host().extractRoot() / record.source.stem(), extractEc);
            }

            rescanDir();
            afterRescan();
            LOG_INFO("mod {} uninstalled", id);
        }

        void applyUninstall(const std::string &id) {
            const auto record = registry::find(id);
            if (!record) {
                if (const auto rejected = registry::findRejected(id))
                    uninstallRejected(id, *rejected);
                else
                    LOG_WARN("uninstall: unknown mod {}", id);
                return;
            }
            if (!canRemoveSource(id, *record))
                return;

            unloadMod(id);

            std::error_code ec;
            fs::remove_all(record->source, ec);
            if (ec) {
                LOG_ERROR("uninstall: could not remove {}: {}", record->source.string(), ec.message());
                registry::setNeedsRestart(id, true);
                rescanDir();
                afterRescan();
                persist();
                return;
            }
            if (record->archive) {
                std::error_code extractEc;
                fs::remove_all(host().extractRoot() / record->source.stem(), extractEc);
            }

            registry::forget(id);
            persist();
            rescanDir();
            afterRescan();
            LOG_INFO("mod {} uninstalled", id);
        }

        bool moveIntoModsFolder(const fs::path &stagedFile, const fs::path &target) {
            std::error_code ec;
            fs::rename(stagedFile, target, ec);
            if (!ec)
                return true;

            ec.clear();
            fs::copy_file(stagedFile, target, fs::copy_options::overwrite_existing, ec);
            std::error_code removeEc;
            fs::remove(stagedFile, removeEc);
            return !ec;
        }

        void applyReplace(const std::string &id, const fs::path &stagedFile, const std::string &fileName) {
            const fs::path target = host().modsRoot() / fileName;
            const auto record = registry::find(id);
            if (record) {
                if (!canRemoveSource(id, *record)) {
                    std::error_code ec;
                    fs::remove(stagedFile, ec);
                    return;
                }

                unloadMod(id);
                std::error_code ec;
                fs::remove_all(record->source, ec);
                if (ec) {
                    LOG_ERROR("replace: could not remove {}: {}", record->source.string(), ec.message());
                    fs::remove(stagedFile, ec);
                    registry::setNeedsRestart(id, true);
                    markDirty();
                    return;
                }
                if (record->archive)
                    fs::remove_all(host().extractRoot() / record->source.stem(), ec);
                registry::detach(id);
            }

            if (!moveIntoModsFolder(stagedFile, target))
                LOG_ERROR("replace: could not move {} into the mods folder", target.filename().string());

            rescanDir();
            afterRescan();
            persist();
            LOG_INFO("mod {} replaced with {}", id, fileName);
        }

        void applySetLoadOrder(const std::vector<std::string> &orderedIds) {
            registry::setLoadOrder(orderedIds);
            hooks::reprioritize();
            requestPersist();
            markDirty();
        }

        void applyReload() {
            rescanDir();
            const std::vector<std::string> added = afterRescan();
            for (const registry::Record &record: registry::snapshot()) {
                if (!record.info.enabled || !record.loaded)
                    continue;
                if (std::find(added.begin(), added.end(), record.info.id) != added.end())
                    continue;
                reloadMod(record.info.id);
            }
            requestPersist();
            markDirty();
        }

        void drainPending() {
            std::deque<PendingOp> ops;
            {
                std::lock_guard<std::mutex> lock(sPendingMutex);
                ops.swap(sPending);
            }

            for (const PendingOp &op: ops) {
                switch (op.type) {
                    case OpType::SetEnabled:
                        applySetEnabled(op.id, op.enabled);
                        break;
                    case OpType::Uninstall:
                        applyUninstall(op.id);
                        break;
                    case OpType::Replace:
                        applyReplace(op.id, op.stagedFile, op.fileName);
                        break;
                    case OpType::SetLoadOrder:
                        applySetLoadOrder(op.orderedIds);
                        break;
                    case OpType::Reload:
                        applyReload();
                        break;
                }
            }
        }

        std::thread s_scanThread;
        std::atomic<bool> s_scanThreadRunning{false};
        std::condition_variable s_scanCv;
        std::mutex s_scanCvMutex;

        std::mutex s_changedModsMutex;
        std::vector<std::string> s_pendingChangedMods;
        std::atomic<bool> s_hasPendingChanges{false};

        void scanWorker() {
            while (s_scanThreadRunning.load(std::memory_order_relaxed)) {
                {
                    std::unique_lock<std::mutex> lock(s_scanCvMutex);
                    s_scanCv.wait_for(lock, std::chrono::milliseconds(500), [&] {
                        return !s_scanThreadRunning.load(std::memory_order_relaxed);
                    });
                }
                if (!s_scanThreadRunning.load(std::memory_order_relaxed))
                    break;

                std::vector<std::string> changed;
                callPetrichor("background change poll", [&] { changed = petrichor_poll_changes(); });
                if (!changed.empty()) {
                    std::lock_guard<std::mutex> lock(s_changedModsMutex);
                    for (auto &id : changed) {
                        if (std::find(s_pendingChangedMods.begin(), s_pendingChangedMods.end(), id) == s_pendingChangedMods.end()) {
                            s_pendingChangedMods.push_back(std::move(id));
                        }
                    }
                    s_hasPendingChanges.store(true, std::memory_order_release);
                }
            }
        }

        void pollChanges(float dt) {
            if (!s_hasPendingChanges.load(std::memory_order_acquire))
                return;

            std::vector<std::string> changed;
            {
                std::lock_guard<std::mutex> lock(s_changedModsMutex);
                changed.swap(s_pendingChangedMods);
                s_hasPendingChanges.store(false, std::memory_order_release);
            }

            for (const std::string &id: changed) {
                const auto record = registry::find(id);
                if (!record || !record->info.enabled || !record->loaded)
                    continue;
                LOG_INFO("mod {} changed on disk, reloading", id);
                reloadMod(id);
            }
        }

        void enqueue(PendingOp op) {
            std::lock_guard<std::mutex> lock(sPendingMutex);
            sPending.push_back(std::move(op));
        }
    }

    void init() {
        if (sInitialized)
            return;
        if (sShuttingDown) {
            LOG_WARN("modding runtime was shut down and cannot be started again in this session");
            return;
        }

        bindMainThread();
        augment_set_logger(&augmentLog);

        const std::string manifestPath = Paths::GetLaunchDir() + "augment.bin";
        if (augment_manifest_load(manifestPath.c_str()) <= 0)
            LOG_WARN(
            "named hooks are unavailable: {} is missing or empty, build with CR_AUGMENT_MANIFEST=ON to generate it",
            manifestPath);

        host().configure();
        registry::loadState();

        addReleaseHandler(&hooks::releaseMod);
        addReleaseHandler(&events::releaseMod);
        addReleaseHandler(&timers::releaseMod);

        const bool hooksWork = augment_self_test() != 0;
        if (!hooksWork)
            LOG_ERROR("augment self-test failed, mod hooks are disabled");
        hooks::setAvailable(hooksWork);

        registerAugmentModules();
        registerGameModules();
        modui::registerModules();
        callPetrichor("startup", [] {
            running::StartScope starting;
            petrichor_run(host(), archiveFormats());
        });
        events::attach();
        afterRescan();

        augment_install_all();

        persist();
        sInitialized = true;

        s_scanThreadRunning.store(true, std::memory_order_relaxed);
        s_scanThread = std::thread(&scanWorker);

        LOG_INFO("modding runtime ready, {} mod(s) found in {}, {} not loaded", registry::snapshot().size(),
                 host().modsRoot().string(), registry::rejected().size());
    }

    void tickIdle(float dt) {
        if (!sInitialized || sShuttingDown)
            return;

        hooks::flush();
        drainPending();
        pollChanges(dt);
        modui::deliverQueued();

        if (sPersistNeeded) {
            persist();
        }

        if (sDirty) {
            sDirty = false;
            notifyListeners();
        }

        if (sReloadAudio) {
            sReloadAudio = false;
            if (gameReady())
                reloadAudio();
        }

        if (sReloadScene) {
            sReloadScene = false;
            if (gameReady() && reloadScene())
                LOG_INFO("reloading the scene :)");
        }
    }

    void preFrame(float dt) {
        if (!sInitialized || sShuttingDown)
            return;

        sGameReady = true;
        hooks::flush();
        events::firePreFrame(dt);
        callPetrichor("tick", [dt] { petrichor_tick(host(), dt); });
    }

    void postFrame() {
        if (!sInitialized || sShuttingDown)
            return;

        hooks::flush();
        events::pollGameState();
        ModuleRegistry::instance().notifyUpdate();
        events::firePostFrame();
        timers::tick();
    }

    void shutdown() {
        if (!sInitialized)
            return;

        sShuttingDown = true;

        if (s_scanThreadRunning.exchange(false)) {
            s_scanCv.notify_all();
            if (s_scanThread.joinable()) {
                s_scanThread.join();
            }
        }

        hooks::setAvailable(false);
        callPetrichor("shutdown", [] { petrichor_stop(host()); });
        shutdownGameModules();
        hooks::releaseAll(false);
        lua::resetCallbackThread(false);
        timers::reset();
        events::reset();
        modui::reset();
        augment_clear();
        persist();
        sInitialized = false;
        sGameReady = false;
    }

    bool gameReady() {
        return sGameReady;
    }

    std::vector<ModInfo> listMods() {
        std::vector<ModInfo> mods;
        for (registry::Record &record: registry::snapshot())
            mods.push_back(std::move(record.info));
        for (registry::Record &record: registry::rejected())
            mods.push_back(std::move(record.info));
        return mods;
    }

    void requestSetEnabled(std::string_view id, bool enabled) {
        PendingOp op;
        op.type = OpType::SetEnabled;
        op.id = id;
        op.enabled = enabled;
        enqueue(std::move(op));
    }

    bool disableBeforeStart(std::string_view id) {
        if (sInitialized || sShuttingDown)
            return false;
        host().configure();
        return registry::storeDisabled(id);
    }

    void requestUninstall(std::string_view id) {
        PendingOp op;
        op.type = OpType::Uninstall;
        op.id = id;
        enqueue(std::move(op));
    }

    void requestReplace(std::string_view id, const fs::path &stagedFile, std::string_view fileName) {
        PendingOp op;
        op.type = OpType::Replace;
        op.id = id;
        op.stagedFile = stagedFile;
        op.fileName = fileName;
        enqueue(std::move(op));
    }

    void requestSetLoadOrder(std::vector<std::string> orderedIds) {
        PendingOp op;
        op.type = OpType::SetLoadOrder;
        op.orderedIds = std::move(orderedIds);
        enqueue(std::move(op));
    }

    void requestReload() {
        PendingOp op;
        op.type = OpType::Reload;
        enqueue(std::move(op));
    }

    int subscribeChanged(ChangedListener listener) {
        const int token = sNextListenerToken++;
        sListeners.emplace_back(token, std::move(listener));
        return token;
    }

    void unsubscribeChanged(int token) {
        std::erase_if(sListeners, [token](const auto &entry) { return entry.first == token; });
    }
}
