#ifndef CR_MODBROWSER_INSTALLER_HPP
#define CR_MODBROWSER_INSTALLER_HPP

#include "cr/net/http.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace cr::modbrowser {
    struct LocalMod {
        std::string id;
        std::string version;
        bool enabled = false;
    };

    struct InstallJob {
        std::string slug;
        std::string url;
        std::string sha256;
        std::uint64_t size = 0;
    };

    struct InstallResult {
        std::string error;
        std::string id;
        std::string name;
        std::string version;
        std::string replacedId;
        std::filesystem::path stagedFile;
        std::string fileName;
        bool manual = false;
    };

    InstallResult installArchive(const InstallJob &job, const std::vector<LocalMod> &localMods, const net::Progress &progress);
}

#endif
