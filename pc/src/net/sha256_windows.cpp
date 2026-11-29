#include "cr/net/sha256.hpp"
#include "cr/core/platform/windows.hpp"

#include <bcrypt.h>

#include <cstdio>
#include <fstream>
#include <vector>

namespace cr::net {
    std::string sha256File(const std::filesystem::path &file) {
        std::ifstream in(file, std::ios::binary);
        BCRYPT_ALG_HANDLE algorithm = nullptr;
        BCRYPT_HASH_HANDLE hash = nullptr;
        if (!in || BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
            return {};

        std::string hex;
        if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
            std::vector<char> buffer(1 << 16);
            while (in) {
                in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
                if (in.gcount() > 0)
                    BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer.data()), static_cast<ULONG>(in.gcount()), 0);
            }

            unsigned char digest[32];
            if (BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0) {
                for (const unsigned char byte: digest) {
                    char pair[3];
                    std::snprintf(pair, sizeof(pair), "%02x", byte);
                    hex += pair;
                }
            }
            BCryptDestroyHash(hash);
        }
        BCryptCloseAlgorithmProvider(algorithm, 0);
        return hex;
    }
}
