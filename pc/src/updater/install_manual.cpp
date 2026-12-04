#include "cr/updater/install.hpp"

namespace cr::updater {
    bool installSupported() {
        return false;
    }

    bool installRelease(const Release &, const net::Progress &, std::string &error) {
        error = "updates have to be installed manually on this platform";
        return false;
    }

    std::optional<Release> finishPreviousUpdate() {
        return std::nullopt;
    }

    bool relaunchGame() {
        return false;
    }
}
