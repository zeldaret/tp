#include "cr/net/http.hpp"
#include "cr/net/transport.hpp"

#include <utility>

namespace cr::net {
    namespace {
        constexpr std::size_t maxAnswerBytes = 1u << 20;
    }

    bool canUpload() {
        return available();
    }

    Response upload(const std::string &url, const std::string &contentType, const std::string &body, const Progress &progress) {
        std::string answer;
        Transfer transfer;
        transfer.post = true;
        transfer.body = &body;
        transfer.contentType = contentType;
        transfer.sent = progress;
        transfer.received = [&](const char *data, std::size_t size) {
            answer.append(data, size);
            return answer.size() <= maxAnswerBytes;
        };

        Response response = send(url, transfer);
        response.body = std::move(answer);
        return response;
    }
}
