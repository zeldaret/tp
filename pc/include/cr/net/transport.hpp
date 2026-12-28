#ifndef CR_NET_TRANSPORT_HPP
#define CR_NET_TRANSPORT_HPP

#include "cr/net/http.hpp"

namespace cr::net {
    struct Transfer {
        bool post = false;
        std::function<void(std::uint64_t total)> started;
        Chunk received;
        const std::string *body = nullptr;
        std::string contentType;
        Progress sent;
    };

    Response send(const std::string &url, const Transfer &transfer);
}

#endif
