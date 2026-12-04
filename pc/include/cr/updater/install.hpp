#ifndef CR_UPDATER_INSTALL_HPP
#define CR_UPDATER_INSTALL_HPP

#include "cr/net/http.hpp"
#include "cr/updater/updater.hpp"

namespace cr::updater {
    bool installSupported();

    bool installRelease(const Release &release, const net::Progress &progress, std::string &error);

    std::optional<Release> finishPreviousUpdate();

    bool relaunchGame();
}

#endif
