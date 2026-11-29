#include "cr/net/http.hpp"
#include "cr/net/transport.hpp"

#include <fstream>

namespace cr::net {
    namespace {
        constexpr std::size_t maxBodyBytes = 16u << 20;

        Response request(const std::string &url, bool post) {
            std::string body;
            Response response = send(url, {post, nullptr, [&](const char *data, std::size_t size) {
                body.append(data, size);
                return body.size() <= maxBodyBytes;
            }});
            response.body = std::move(body);
            return response;
        }
    }

    Response get(const std::string &url) {
        return request(url, false);
    }

    Response post(const std::string &url) {
        return request(url, true);
    }

    bool download(const std::string &url, const std::filesystem::path &file, const Progress &progress, std::string &error) {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        if (!out) {
            error = "could not create " + file.filename().string();
            return false;
        }

        std::uint64_t total = 0;
        std::uint64_t received = 0;
        const Response response = send(url, {false, [&](std::uint64_t size) { total = size; }, [&](const char *data, std::size_t size) {
            out.write(data, static_cast<std::streamsize>(size));
            received += size;
            return out.good() && (!progress || progress(received, total));
        }});
        out.close();

        if (!response.error.empty()) {
            error = response.error;
            return false;
        }
        if (response.status != 200) {
            error = "download failed with status " + std::to_string(response.status);
            return false;
        }
        if (total != 0 && received != total) {
            error = "download was incomplete";
            return false;
        }
        return true;
    }
}
