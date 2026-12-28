#ifndef CR_NET_HTTP_HPP
#define CR_NET_HTTP_HPP

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace cr::net {
    struct Response {
        int status = 0;
        std::string body;
        std::string error;
    };

    using Chunk = std::function<bool(const char *data, std::size_t size)>;
    using Progress = std::function<bool(std::uint64_t received, std::uint64_t total)>;

    bool available();

    Response get(const std::string &url);

    Response post(const std::string &url);

    bool canUpload();

    Response upload(const std::string &url, const std::string &contentType, const std::string &body, const Progress &progress);

    bool download(const std::string &url, const std::filesystem::path &file, const Progress &progress, std::string &error);
}

#endif
