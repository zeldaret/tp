#ifndef CR_MOD_OVERRIDES_HPP
#define CR_MOD_OVERRIDES_HPP

#include <dolphin/dvd.h>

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

#if PC_MOD

    Bytes load(std::string_view gamePath);

    Bytes read(std::string_view gamePath);

    bool rawFilePath(std::string_view gamePath, std::string &out);

    BOOL fastOpen(s32 entryNum, DVDFileInfo *info);

    void invalidate();

#else

    inline Bytes read(std::string_view) {
        return {};
    }

    inline Bytes load(std::string_view) {
        return {};
    }

    inline bool rawFilePath(std::string_view, std::string &) {
        return false;
    }

    inline BOOL fastOpen(s32 entryNum, DVDFileInfo *info) {
        return DVDFastOpen(entryNum, info);
    }

    inline void invalidate() {
    }

#endif
}

#endif
