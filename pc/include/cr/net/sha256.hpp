#ifndef CR_NET_SHA256_HPP
#define CR_NET_SHA256_HPP

#include <filesystem>
#include <string>

namespace cr::net {
    std::string sha256File(const std::filesystem::path &file);
}

#endif
