#include "cr/modbrowser/browser.hpp"
#include "cr/core/version.hpp"
#include "cr/modbrowser/catalog_cache.hpp"
#include "cr/modbrowser/images.hpp"
#include "cr/modbrowser/instance.hpp"
#include "cr/modbrowser/task_queue.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <atomic>
#include <functional>
#include <mutex>

namespace cr::modbrowser {
    namespace {
        constexpr std::uint64_t progressStepBytes = 256u << 10;

        std::mutex stateMutex;
        Status state;
        std::optional<InstallResult> finishedInstall;
        std::atomic<bool> raiseRequested{false};
        std::atomic<bool> installing{false};
        TaskQueue foreground;
        TaskQueue background;
        TaskQueue installs;

        void update(const std::function<void(Status &)> &change) {
            std::lock_guard lock(stateMutex);
            change(state);
            ++state.revision;
        }

        const ModVersion *latestVersion(const ModDetail &mod) {
            const auto latest = std::find_if(mod.versions.begin(), mod.versions.end(),
                                             [&mod](const ModVersion &version) { return version.version == mod.summary.latestVersion; });
            if (latest != mod.versions.end())
                return &*latest;
            return mod.versions.empty() ? nullptr : &mod.versions.front();
        }

        bool needsNewerGame(const ModVersion &version) {
            const version::Version required = version::parse(version.gameVersion);
            const version::Version running = version::parse(APP_VERSION);
            return version::isValid(required) && version::isValid(running) && required > running;
        }

        bool isCurrentQuery(const Query &query) {
            std::lock_guard lock(stateMutex);
            return state.listing.query == query;
        }

        bool isCurrentMod(const std::string &slug) {
            std::lock_guard lock(stateMutex);
            return state.detail.slug == slug;
        }

        ModDetail listedSummary(const Status &status, const std::string &slug) {
            ModDetail mod;
            const auto listed = std::find_if(status.listing.page.mods.begin(), status.listing.page.mods.end(),
                                             [&slug](const ModSummary &summary) { return summary.slug == slug; });
            if (listed == status.listing.page.mods.end())
                return mod;
            mod.summary = *listed;
            if (!listed->cover.url.empty())
                mod.gallery.push_back(listed->cover);
            return mod;
        }

        void loadFilters() {
            std::vector<FilterOption> categories;
            std::vector<FilterOption> labels;
            std::string error;
            if (!fetchCategories(categories, error) || !fetchLabels(labels, error)) {
                LOG_WARN("mod filters: {}", error);
                return;
            }
            update([&](Status &status) {
                status.categories = std::move(categories);
                status.labels = std::move(labels);
            });
        }

        void loadMod(const std::string &slug) {
            if (!isCurrentMod(slug))
                return;

            ModDetail mod;
            std::string error;
            const bool loaded = fetchMod(slug, mod, error);
            if (loaded)
                cache::storeMod(slug, mod);
            update([&](Status &status) {
                if (status.detail.slug != slug)
                    return;
                status.detail.load = loaded ? Load::Ready : Load::Failed;
                status.detail.error = error;
                if (loaded)
                    status.detail.mod = std::move(mod);
            });
        }

        void showMod(const std::string &slug) {
            const std::optional<cache::CachedMod> cached = cache::mod(slug);
            update([&](Status &status) {
                ModDetail seed = cached ? cached->mod : listedSummary(status, slug);
                status.detail = {};
                status.detail.load = cached ? Load::Ready : Load::Loading;
                status.detail.slug = slug;
                status.detail.mod = std::move(seed);
            });
            if (!cached || !cached->fresh)
                foreground.push([slug] { loadMod(slug); });
        }

        void prefetchPage(const Query &query) {
            const std::optional<cache::CachedPage> cached = cache::page(query);
            if (cached && cached->fresh)
                return;

            Page page;
            std::string error;
            if (fetchPage(query, page, error))
                cache::storePage(query, page);
        }

        void loadPage(const Query &query) {
            if (!isCurrentQuery(query))
                return;

            Page page;
            std::string error;
            const bool loaded = fetchPage(query, page, error);
            if (loaded)
                cache::storePage(query, page);
            update([&](Status &status) {
                if (status.listing.query != query)
                    return;
                status.listing.load = loaded ? Load::Ready : Load::Failed;
                status.listing.error = error;
                if (loaded)
                    status.listing.page = page;
            });

            if (loaded && query.page < page.totalPages) {
                Query next = query;
                ++next.page;
                background.push([next] { prefetchPage(next); });
            }
        }

        void loadCode(const std::string &code) {
            std::string slug;
            std::string error;
            if (!resolveCode(code, slug, error)) {
                update([&](Status &status) {
                    status.detail = {};
                    status.detail.load = Load::Failed;
                    status.detail.error = error;
                });
                return;
            }
            showMod(slug);
        }

        void beginInstall(const std::string &target, const std::string &name) {
            update([&](Status &status) {
                status.install = {};
                status.install.phase = InstallPhase::Downloading;
                status.install.target = target;
                status.install.name = name;
            });
        }

        InstallResult failedInstall(const std::string &error) {
            InstallResult result;
            result.error = error;
            return result;
        }

        void finishInstall(InstallResult result) {
            update([&](Status &status) {
                status.install.phase = result.error.empty() ? InstallPhase::Done : InstallPhase::Failed;
                status.install.error = result.error;
                if (!result.name.empty())
                    status.install.name = result.name;
            });
            std::lock_guard lock(stateMutex);
            finishedInstall = std::move(result);
            installing = false;
        }

        net::Progress reportProgress() {
            return [reported = std::uint64_t(0)](std::uint64_t received, std::uint64_t total) mutable {
                if (received - reported >= progressStepBytes || (total != 0 && received >= total)) {
                    reported = received;
                    update([&](Status &status) {
                        status.install.received = received;
                        status.install.total = total;
                    });
                }
                return true;
            };
        }

        void runCatalogInstall(const std::string &slug, const ModVersion &version, const std::vector<LocalMod> &localMods) {
            std::string url;
            std::string error;
            if (!fetchDownloadUrl(slug, version.version, url, error))
                return finishInstall(failedInstall(error));
            finishInstall(installArchive({slug, url, {}, version.fileSize}, localMods, reportProgress()));
        }

        void runLinkedInstall(const Link &link, const std::vector<LocalMod> &localMods) {
            finishInstall(installArchive({{}, link.value, link.sha256, 0}, localMods, reportProgress()));
        }

        void showLink(const Link &link) {
            update([&](Status &status) { status.link = link; });
            if (link.kind == LinkKind::Mod)
                showMod(link.value);
            else if (link.kind == LinkKind::Code)
                foreground.push([code = link.value] { loadCode(code); });
        }

        void receiveLink(const std::string &text) {
            const std::optional<Link> link = parseLink(text);
            if (!link) {
                LOG_WARN("ignoring link {}", text);
                return;
            }
            raiseRequested = true;
            showLink(*link);
        }
    }

    bool forwardLaunchLink(int argc, char **argv) {
        const std::string link = linkArgument(argc, argv);
        if (link.empty())
            return false;
        if (forwardToRunningGame(link))
            return true;
        enterGameFolder();
        return false;
    }

    void start(const std::string &launchLink) {
        registerLinkHandler();
        startLinkListener(receiveLink);
        background.push(loadFilters);
        if (!launchLink.empty())
            receiveLink(launchLink);
    }

    void shutdown() {
        stopLinkListener();
        foreground.stop();
        background.stop();
        installs.stop();
        images::shutdown();
    }

    void search(const Query &query) {
        const std::optional<cache::CachedPage> cached = cache::page(query);
        bool needFilters = false;
        update([&](Status &status) {
            needFilters = status.categories.empty();
            status.listing.query = query;
            status.listing.error.clear();
            status.listing.load = cached ? Load::Ready : Load::Loading;
            if (cached)
                status.listing.page = cached->page;
        });
        if (needFilters)
            background.push(loadFilters);
        if (!cached || !cached->fresh)
            foreground.push([query] { loadPage(query); });
    }

    void openMod(const std::string &slug) {
        showMod(slug);
    }

    void prefetchMod(const std::string &slug) {
        background.push([slug] {
            const std::optional<cache::CachedMod> cached = cache::mod(slug);
            if (cached && cached->fresh)
                return;

            ModDetail mod;
            std::string error;
            if (fetchMod(slug, mod, error))
                cache::storeMod(slug, mod);
        });
    }

    void openText(const std::string &text) {
        if (const std::optional<Link> link = parseLink(text))
            return showLink(*link);
        if (text.starts_with("https://"))
            return showLink({LinkKind::Archive, text, {}});
        showLink({LinkKind::Code, text, {}});
    }

    void installLatest(const std::vector<LocalMod> &localMods) {
        const Status current = status();
        const ModVersion *version = current.detail.load == Load::Ready ? latestVersion(current.detail.mod) : nullptr;
        if (!version || installing.exchange(true))
            return;

        const std::string slug = current.detail.mod.summary.slug;
        beginInstall(slug, current.detail.mod.summary.name);
        if (needsNewerGame(*version))
            return finishInstall(failedInstall("this mod needs Courage Reborn " + version->gameVersion + " or newer, you have " + APP_VERSION));
        installs.push([slug, version = *version, localMods] { runCatalogInstall(slug, version, localMods); });
    }

    void installLinked(const std::vector<LocalMod> &localMods) {
        const std::optional<Link> link = status().link;
        if (!link || link->kind != LinkKind::Archive || installing.exchange(true))
            return;

        beginInstall(link->value, {});
        installs.push([link = *link, localMods] { runLinkedInstall(link, localMods); });
    }

    void dismissLink() {
        update([](Status &status) { status.link.reset(); });
    }

    std::optional<InstallResult> takeFinishedInstall() {
        std::lock_guard lock(stateMutex);
        return std::exchange(finishedInstall, std::nullopt);
    }

    bool takeRaiseRequest() {
        return raiseRequested.exchange(false);
    }

    bool hasPendingLink() {
        std::lock_guard lock(stateMutex);
        return state.link.has_value();
    }

    Status status() {
        std::lock_guard lock(stateMutex);
        return state;
    }

    int revision() {
        std::lock_guard lock(stateMutex);
        return state.revision;
    }
}
