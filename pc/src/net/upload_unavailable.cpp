#include "cr/net/http.hpp"

namespace cr::net {
    bool canUpload() {
        return false;
    }

    Response upload(const std::string &, const std::string &, const std::string &, const Progress &) {
        return {0, {}, "this version of the game cannot upload"};
    }
}
