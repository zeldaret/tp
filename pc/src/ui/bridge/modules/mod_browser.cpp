#include "cr/ui/bridge/module.hpp"

#if PC_MOD

#include "cr/core/version.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/modbrowser/browser.hpp"
#include "cr/modbrowser/records.hpp"
#include "cr/net/http.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/session.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <string>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        constexpr int maxPerPage = 48;

        const char *loadName(modbrowser::Load load) {
            switch (load) {
                case modbrowser::Load::Loading:
                    return "loading";
                case modbrowser::Load::Ready:
                    return "ready";
                case modbrowser::Load::Failed:
                    return "failed";
                case modbrowser::Load::Idle:
                    break;
            }
            return "idle";
        }

        const char *installPhaseName(modbrowser::InstallPhase phase) {
            switch (phase) {
                case modbrowser::InstallPhase::Downloading:
                    return "downloading";
                case modbrowser::InstallPhase::Done:
                    return "done";
                case modbrowser::InstallPhase::Failed:
                    return "failed";
                case modbrowser::InstallPhase::Idle:
                    break;
            }
            return "idle";
        }

        const char *linkKindName(modbrowser::LinkKind kind) {
            switch (kind) {
                case modbrowser::LinkKind::Code:
                    return "code";
                case modbrowser::LinkKind::Archive:
                    return "archive";
                case modbrowser::LinkKind::Mod:
                    break;
            }
            return "mod";
        }

        const char *compatibility(const std::string &gameVersion) {
            const version::Version required = version::parse(gameVersion);
            const version::Version running = version::parse(APP_VERSION);
            if (!version::isValid(required) || !version::isValid(running))
                return "unknown";
            return required > running ? "needsNewerGame" : "compatible";
        }

        Json imageJson(const modbrowser::MediaImage &image) {
            return {{"url", image.url}, {"width", image.width}, {"height", image.height}};
        }

        Json summaryJson(const modbrowser::ModSummary &mod) {
            return {
                {"slug", mod.slug},
                {"name", mod.name},
                {"summary", mod.summary},
                {"author", mod.author},
                {"category", mod.category},
                {"labels", mod.labels},
                {"latestVersion", mod.latestVersion},
                {"gameCode", mod.gameCode},
                {"downloads", mod.downloads},
                {"likes", mod.likes},
                {"adult", mod.adult},
                {"official", mod.official},
                {"cover", imageJson(mod.cover)},
                {"updatedAt", mod.updatedAt},
                {"pageUrl", modbrowser::modPageUrl(mod.slug)},
            };
        }

        Json versionJson(const modbrowser::ModVersion &version) {
            return {
                {"version", version.version},
                {"releasedAt", version.releasedAt},
                {"changelog", version.changelog},
                {"fileName", version.fileName},
                {"fileSize", version.fileSize},
                {"gameVersion", version.gameVersion},
                {"compatibility", compatibility(version.gameVersion)},
            };
        }

        Json detailJson(const modbrowser::Detail &detail) {
            Json mod = nullptr;
            if (!detail.mod.summary.slug.empty()) {
                mod = summaryJson(detail.mod.summary);
                mod["description"] = detail.mod.description;
                mod["requirements"] = detail.mod.requirements;
                mod["license"] = detail.mod.license;
                mod["sourceUrl"] = detail.mod.sourceUrl;
                mod["gallery"] = Json::array();
                for (const modbrowser::MediaImage &image: detail.mod.gallery)
                    mod["gallery"].push_back(imageJson(image));
                mod["createdAt"] = detail.mod.createdAt;
                mod["views"] = detail.mod.views;
                mod["versions"] = Json::array();
                for (const modbrowser::ModVersion &version: detail.mod.versions)
                    mod["versions"].push_back(versionJson(version));
            }
            return {{"load", loadName(detail.load)}, {"error", detail.error}, {"slug", detail.slug}, {"mod", mod}};
        }

        Json queryJson(const modbrowser::Query &query) {
            return {
                {"text", query.text},
                {"category", query.category},
                {"labels", query.labels},
                {"official", query.official},
                {"sort", query.sort},
                {"page", query.page},
                {"perPage", query.perPage},
            };
        }

        Json listingJson(const modbrowser::Listing &listing) {
            Json mods = Json::array();
            for (const modbrowser::ModSummary &mod: listing.page.mods)
                mods.push_back(summaryJson(mod));

            return {
                {"load", loadName(listing.load)},
                {"error", listing.error},
                {"query", queryJson(listing.query)},
                {"mods", mods},
                {"page", listing.page.page},
                {"totalPages", listing.page.totalPages},
                {"total", listing.page.total},
            };
        }

        Json filterJson(const std::vector<modbrowser::FilterOption> &options) {
            Json list = Json::array();
            for (const modbrowser::FilterOption &option: options)
                list.push_back({{"slug", option.slug}, {"name", option.name}, {"modCount", option.modCount}});
            return list;
        }

        Json installsJson() {
            const std::vector<modbrowser::InstallRecord> records = modbrowser::installRecords();
            Json list = Json::array();
            for (const mod::ModInfo &info: mod::listMods()) {
                const auto record = std::find_if(records.begin(), records.end(), [&info](const modbrowser::InstallRecord &entry) { return entry.id == info.id; });
                const bool fromBrowser = record != records.end() && !record->manual;
                list.push_back({
                    {"slug", record != records.end() ? record->slug : std::string()},
                    {"id", info.id},
                    {"version", info.version},
                    {"enabled", info.enabled},
                    {"manual", !fromBrowser},
                });
            }
            return list;
        }

        Json installJson(const modbrowser::Install &install) {
            return {
                {"phase", installPhaseName(install.phase)},
                {"target", install.target},
                {"name", install.name},
                {"received", install.received},
                {"total", install.total},
                {"error", install.error},
            };
        }

        Json linkJson(const std::optional<modbrowser::Link> &link) {
            if (!link)
                return nullptr;
            return {{"kind", linkKindName(link->kind)}, {"value", link->value}, {"verified", !link->sha256.empty()}};
        }

        Json stateJson() {
            const modbrowser::Status status = modbrowser::status();
            return {
                {"online", net::available()},
                {"gameVersion", APP_VERSION},
                {"siteUrl", modbrowser::siteUrl},
                {"listing", listingJson(status.listing)},
                {"categories", filterJson(status.categories)},
                {"labels", filterJson(status.labels)},
                {"detail", detailJson(status.detail)},
                {"install", installJson(status.install)},
                {"installs", installsJson()},
                {"link", linkJson(status.link)},
            };
        }

        std::vector<modbrowser::LocalMod> localMods() {
            std::vector<modbrowser::LocalMod> mods;
            for (const mod::ModInfo &info: mod::listMods())
                mods.push_back({info.id, info.version, info.enabled});
            return mods;
        }

        void pauseForLink() {
            if (phase() == Phase::Game && !overlay().visible())
                overlay().openMenu("/pause");
        }

        void raiseWindow() {
            int count = 0;
            SDL_Window **windows = SDL_GetWindows(&count);
            if (windows && count > 0)
                SDL_RaiseWindow(windows[0]);
            SDL_free(windows);
        }

        class ModBrowser final : public Module {
        public:
            ModBrowser() {
                answer("modbrowser/state", &ModBrowser::state);
                on("modbrowser/search", &ModBrowser::search);
                on("modbrowser/open", &ModBrowser::open);
                on("modbrowser/prefetch", &ModBrowser::prefetch);
                on("modbrowser/enter", &ModBrowser::enter);
                on("modbrowser/install", &ModBrowser::install);
                on("modbrowser/install-link", &ModBrowser::installLink);
                on("modbrowser/uninstall", &ModBrowser::uninstall);
                on("modbrowser/dismiss-link", &ModBrowser::dismissLink);
                subscription_ = mod::subscribeChanged([this] { modsChanged_ = true; });
            }

            ~ModBrowser() override {
                mod::unsubscribeChanged(subscription_);
            }

            void tick(float) override {
                if (std::optional<modbrowser::InstallResult> result = modbrowser::takeFinishedInstall())
                    finishInstall(*result);
                if (modbrowser::takeRaiseRequest())
                    raiseWindow();
                if (modbrowser::hasPendingLink())
                    pauseForLink();

                const int revision = modbrowser::revision();
                if (revision == announced_ && !modsChanged_)
                    return;
                announced_ = revision;
                modsChanged_ = false;
                Json event = stateJson();
                event["type"] = "modbrowser/changed";
                emit(event);
            }

        private:
            static Json state(const Json &) {
                return stateJson();
            }

            static void search(const Json &message) {
                modbrowser::Query query;
                query.text = message.value("text", "");
                query.category = message.value("category", "");
                query.labels = message.value("labels", std::vector<std::string>());
                query.official = message.value("official", false);
                query.sort = message.value("sort", "");
                query.page = std::max(1, message.value("page", 1));
                query.perPage = std::clamp(message.value("perPage", 12), 1, maxPerPage);
                modbrowser::search(query);
            }

            static void open(const Json &message) {
                modbrowser::openMod(message.value("slug", ""));
            }

            static void prefetch(const Json &message) {
                modbrowser::prefetchMod(message.value("slug", ""));
            }

            static void enter(const Json &message) {
                modbrowser::openText(message.value("text", ""));
            }

            static void install(const Json &) {
                modbrowser::installLatest(localMods());
            }

            static void installLink(const Json &) {
                modbrowser::installLinked(localMods());
            }

            static void uninstall(const Json &message) {
                const std::string id = message.value("id", "");
                mod::requestUninstall(id);
                modbrowser::forgetRecord(id);
            }

            static void dismissLink(const Json &) {
                modbrowser::dismissLink();
            }

            void finishInstall(const modbrowser::InstallResult &result) const {
                if (result.error.empty() && !result.manual) {
                    if (!result.stagedFile.empty())
                        mod::requestReplace(result.replacedId, result.stagedFile, result.fileName);
                    else
                        mod::requestReload();
                }
                emit({{"type", "modbrowser/installed"}, {"name", result.name}, {"version", result.version}, {"error", result.error}, {"manual", result.manual}});
            }

            int subscription_ = 0;
            int announced_ = -1;
            bool modsChanged_ = false;
        };

        CR_BRIDGE_MODULE(ModBrowser)
    }
}

#endif
