#ifndef CR_REPORT_REPORT_HPP
#define CR_REPORT_REPORT_HPP

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace cr::report {
    enum class Phase {
        Idle,
        Sending,
        Sent,
        Failed,
    };

    struct CrashMod {
        std::string id;
        std::string name;
        bool starting = false;
        bool canTurnOff = false;
    };

    struct Crash {
        std::string id;
        std::string summary;
        std::string exception;
        std::string place;
        std::string time;
        std::string version;
        std::string system;
        std::string memory;
        std::string graphics;
        std::string details;
        std::uintmax_t logSize = 0;
        std::uintmax_t dumpSize = 0;
        std::optional<CrashMod> mod;
    };

    struct State {
        Phase phase = Phase::Idle;
        std::string reportId;
        std::string error;
        std::filesystem::path folder;
        float progress = 0.0f;
        std::optional<Crash> crash;
        int revision = 0;
    };

    struct CrashAnswer {
        std::string description;
        std::string contact;
        bool includeLog = true;
        bool includeDump = false;
    };

    struct Bug {
        std::string category;
        std::string title;
        std::string description;
        std::string contact;
        bool includeScreenshot = true;
        bool includeLog = true;
    };

    State state();

    bool openCrash(const std::string &name);

    bool openPendingCrash();

    void sendCrash(const CrashAnswer &answer);

    void sendBug(const Bug &bug);

    void retry();

    void reset();

    void leaveCrash(bool restart);

    void turnOffModAndRestart();

    bool crashLeft();

    bool restartWanted();

    void closeCrash();

    void shutdown();
}

#endif
