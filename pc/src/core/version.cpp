#include "cr/core/version.hpp"

#include <charconv>

namespace cr::version {
    Version parse(std::string_view text) {
        Version version{};
        const char *cursor = text.data();
        const char *end = text.data() + text.size();
        for (int &part: version) {
            const auto [next, error] = std::from_chars(cursor, end, part);
            if (error != std::errc() || next == end || *next != '.')
                break;
            cursor = next + 1;
        }
        return version;
    }

    bool isValid(const Version &version) {
        return version != Version{};
    }
}
