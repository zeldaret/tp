#include "cr/net/transport.hpp"

#if CR_HTTPS
#include <httplib.h>

#include <cstdlib>
#endif

namespace cr::net {
#if CR_HTTPS
    namespace {
        constexpr int connectTimeoutSeconds = 10;
        constexpr int transferTimeoutSeconds = 30;
    }

    bool available() {
        return true;
    }

    Response send(const std::string &url, const Transfer &transfer) {
        Response response;
        const std::size_t schemeEnd = url.find("://");
        const std::size_t hostEnd = schemeEnd == std::string::npos ? std::string::npos : url.find('/', schemeEnd + 3);
        const std::string base = url.substr(0, hostEnd);
        const std::string path = hostEnd == std::string::npos ? "/" : url.substr(hostEnd);

        httplib::Client client(base);
        client.set_follow_location(true);
        client.set_connection_timeout(connectTimeoutSeconds);
        client.set_read_timeout(transferTimeoutSeconds);

        bool canceled = false;
        const httplib::Headers headers = {{"User-Agent", "CourageReborn"}};
        const auto result = client.Get(
            path, headers,
            [&](const httplib::Response &reply) {
                response.status = reply.status;
                if (transfer.started)
                    transfer.started(std::strtoull(reply.get_header_value("Content-Length").c_str(), nullptr, 10));
                return true;
            },
            [&](const char *data, std::size_t size) {
                canceled = !transfer.received(data, size);
                return !canceled;
            });

        if (!result)
            response.error = canceled ? "transfer canceled" : "network error: " + httplib::to_string(result.error());
        return response;
    }
#else
    bool available() {
        return false;
    }

    Response send(const std::string &, const Transfer &) {
        return {0, {}, "this build has no https support"};
    }
#endif
}
