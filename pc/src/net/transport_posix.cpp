#include "cr/net/transport.hpp"

#if CR_HTTPS
#include <httplib.h>

#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#endif

namespace cr::net {
#if CR_HTTPS
    namespace {
        constexpr int connectTimeoutSeconds = 10;
        constexpr int transferTimeoutSeconds = 30;

        constexpr const char *caBundles[] = {
            "/etc/ssl/certs/ca-certificates.crt",
            "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem",
            "/etc/pki/tls/certs/ca-bundle.crt",
            "/etc/ssl/ca-bundle.pem",
            "/etc/ssl/cert.pem",
        };

        std::string findCaBundle() {
            if (std::getenv("SSL_CERT_FILE") || std::getenv("SSL_CERT_DIR"))
                return {};
            for (const char *bundle : caBundles) {
                std::error_code error;
                if (std::filesystem::is_regular_file(bundle, error))
                    return bundle;
            }
            return {};
        }

        httplib::Client &clientFor(const std::string &base) {
            thread_local std::map<std::string, std::unique_ptr<httplib::Client>> clients;
            std::unique_ptr<httplib::Client> &client = clients[base];
            if (!client) {
                client = std::make_unique<httplib::Client>(base);
                client->set_ca_cert_path(findCaBundle());
                client->set_follow_location(true);
                client->set_keep_alive(true);
                client->set_connection_timeout(connectTimeoutSeconds);
                client->set_read_timeout(transferTimeoutSeconds);
            }
            return *client;
        }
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

        httplib::Client &client = clientFor(base);

        bool canceled = false;
        const httplib::Headers headers = {{"User-Agent", "CourageReborn"}};
        if (transfer.post) {
            const auto result = client.Post(path, headers, std::string(), "application/json");
            if (!result)
                return {0, {}, "network error: " + httplib::to_string(result.error())};
            response.status = result->status;
            if (transfer.started)
                transfer.started(result->body.size());
            if (!transfer.received(result->body.data(), result->body.size()))
                response.error = "transfer canceled";
            return response;
        }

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
