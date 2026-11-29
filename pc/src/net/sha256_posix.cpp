#include "cr/net/sha256.hpp"

#if CR_HTTPS
#include <openssl/evp.h>

#include <cstdio>
#include <fstream>
#include <memory>
#include <vector>
#endif

namespace cr::net {
#if CR_HTTPS
    std::string sha256File(const std::filesystem::path &file) {
        std::ifstream in(file, std::ios::binary);
        const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
        if (!in || !context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
            return {};

        std::vector<char> buffer(1 << 16);
        while (in) {
            in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
            if (in.gcount() > 0)
                EVP_DigestUpdate(context.get(), buffer.data(), static_cast<std::size_t>(in.gcount()));
        }

        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int length = 0;
        if (EVP_DigestFinal_ex(context.get(), digest, &length) != 1)
            return {};

        std::string hex;
        for (unsigned int index = 0; index < length; ++index) {
            char pair[3];
            std::snprintf(pair, sizeof(pair), "%02x", digest[index]);
            hex += pair;
        }
        return hex;
    }
#else
    std::string sha256File(const std::filesystem::path &) {
        return {};
    }
#endif
}
