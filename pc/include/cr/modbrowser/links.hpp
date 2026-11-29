#ifndef CR_MODBROWSER_LINKS_HPP
#define CR_MODBROWSER_LINKS_HPP

#include <optional>
#include <string>
#include <string_view>

namespace cr::modbrowser {
    inline constexpr const char *linkScheme = "couragereborn";

    enum class LinkKind {
        Mod,
        Code,
        Archive,
    };

    struct Link {
        LinkKind kind = LinkKind::Mod;
        std::string value;
        std::string sha256;
    };

    std::optional<Link> parseLink(std::string_view text);

    std::string linkArgument(int argc, char **argv);
}

#endif
