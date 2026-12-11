#ifndef CR_MODBROWSER_ARCHIVE_HPP
#define CR_MODBROWSER_ARCHIVE_HPP

#include <filesystem>
#include <string>
#include <vector>

namespace cr::modbrowser {
    struct Manifest {
        std::string id;
        std::string name;
        std::string version;
        std::string hostVersion;
        std::string engineVersion;
        std::vector<std::string> dependencies;
        std::vector<std::string> conflicts;
    };

    bool inspectArchive(const std::filesystem::path &file, Manifest &manifest, std::string &error);
}

#endif
