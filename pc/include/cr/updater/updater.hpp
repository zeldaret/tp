#ifndef CR_UPDATER_UPDATER_HPP
#define CR_UPDATER_UPDATER_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace cr::updater {
    enum class Phase {
        Idle,
        Checking,
        UpToDate,
        Available,
        Downloading,
        Installing,
        Installed,
        Failed,
    };

    struct Release {
        std::string version;
        std::string name;
        std::string notes;
        std::string published;
        std::string pageUrl;
        std::string assetUrl;
        std::string sha256;
        std::uint64_t size = 0;
    };

    struct Status {
        Phase phase = Phase::Idle;
        std::optional<Release> latest;
        std::vector<Release> releases;
        std::string error;
        std::uint64_t received = 0;
        std::uint64_t total = 0;
        std::optional<Release> updated;
        int revision = 0;
    };

    void start();

    void shutdown();

    void check();

    void install();

    void acknowledgeUpdate();

    bool canInstall();

    bool relaunch();

    Status status();

    int revision();
}

#endif
