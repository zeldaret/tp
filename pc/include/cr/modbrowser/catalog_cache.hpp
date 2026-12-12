#ifndef CR_MODBROWSER_CATALOG_CACHE_HPP
#define CR_MODBROWSER_CATALOG_CACHE_HPP

#include "cr/modbrowser/api.hpp"

#include <optional>
#include <string>

namespace cr::modbrowser::cache {
    struct CachedPage {
        Page page;
        bool fresh = false;
    };

    struct CachedMod {
        ModDetail mod;
        bool fresh = false;
    };

    std::optional<CachedPage> page(const Query &query);

    void storePage(const Query &query, const Page &page);

    std::optional<CachedMod> mod(const std::string &slug);

    void storeMod(const std::string &slug, const ModDetail &mod);
}

#endif
