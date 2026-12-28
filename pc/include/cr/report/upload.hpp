#ifndef CR_REPORT_UPLOAD_HPP
#define CR_REPORT_UPLOAD_HPP

#include "cr/net/http.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace cr::report {
    struct Part {
        std::string name;
        std::string contentType;
        std::filesystem::path file;
    };

    struct UploadResult {
        std::string reportId;
        std::string error;
    };

    UploadResult upload(const std::vector<Part> &parts, const net::Progress &progress);
}

#endif
