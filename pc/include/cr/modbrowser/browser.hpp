#ifndef CR_MODBROWSER_BROWSER_HPP
#define CR_MODBROWSER_BROWSER_HPP

#include "cr/modbrowser/api.hpp"
#include "cr/modbrowser/installer.hpp"
#include "cr/modbrowser/links.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace cr::modbrowser {
    enum class Load {
        Idle,
        Loading,
        Ready,
        Failed,
    };

    enum class InstallPhase {
        Idle,
        Downloading,
        Done,
        Failed,
    };

    struct Listing {
        Load load = Load::Idle;
        std::string error;
        Query query;
        Page page;
    };

    struct Detail {
        Load load = Load::Idle;
        std::string error;
        std::string slug;
        ModDetail mod;
    };

    struct Install {
        InstallPhase phase = InstallPhase::Idle;
        std::string target;
        std::string name;
        std::uint64_t received = 0;
        std::uint64_t total = 0;
        std::string error;
    };

    struct Status {
        Listing listing;
        std::vector<FilterOption> categories;
        std::vector<FilterOption> labels;
        Detail detail;
        Install install;
        std::optional<Link> link;
        int revision = 0;
    };

    bool forwardLaunchLink(int argc, char **argv);

    void start(const std::string &launchLink);

    void shutdown();

    void search(const Query &query);

    void openMod(const std::string &slug);

    void prefetchMod(const std::string &slug);

    void openText(const std::string &text);

    void installLatest(const std::vector<LocalMod> &localMods);

    void installLinked(const std::vector<LocalMod> &localMods);

    void dismissLink();

    std::optional<InstallResult> takeFinishedInstall();

    bool takeRaiseRequest();

    bool hasPendingLink();

    Status status();

    int revision();
}

#endif
