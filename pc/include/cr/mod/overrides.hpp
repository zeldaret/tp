#ifndef CR_MOD_OVERRIDES_HPP
#define CR_MOD_OVERRIDES_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cr::mod {
    std::string normalizeVirtualPath(std::string_view vpath);
}

namespace cr::mod::overrides {
    using Bytes = std::shared_ptr<const std::vector<std::uint8_t>>;

#if CR_MODDING

    Bytes load(std::string_view gamePath);

    Bytes read(std::string_view gamePath);

    void invalidate();

#else

    inline Bytes read(std::string_view) {
        return {};
    }

    inline Bytes load(std::string_view) {
        return {};
    }

    inline void invalidate() {
    }

#endif
}

#endif
