#pragma once

#include "esfa/interface/registry.hpp"

#include <functional>
#include <string>

namespace cr::assets {
    extern esfa::interface::Registry registry;

    enum class Readiness {
        Ready,
        NeedsDisc,
        Failed,
    };

    enum class InstallStage {
        Extracting,
        Converting,
    };

    enum class InstallError {
        None,
        NotDisc,
        WrongDisc,
        Format,
        Read,
        Corrupt,
        Convert,
        Busy,
        NotGameFolder,
        WiiDisc,
    };

    using InstallReport = std::function<void(InstallStage stage, int done, int total)>;

    Readiness prepare(const std::string& disc_location);

    InstallError install(const std::string& isoPath, const InstallReport& report);

    bool installWithDialogs(const std::string& disc_location);

    const std::string& failureReason();

    std::string findUnusableBootFile();
}

namespace cr::boot::assets {
    bool IsValidDiscImage(const char* path);
}
