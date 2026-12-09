#ifndef CR_UPDATER_RELEASES_HPP
#define CR_UPDATER_RELEASES_HPP

#include "cr/updater/updater.hpp"

namespace cr::updater {
    std::vector<Release> parseReleases(const std::string &json);

    bool isNewer(const std::string &version, const std::string &current);
}

#endif
