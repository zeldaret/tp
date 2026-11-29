#include "cr/modbrowser/links.hpp"

#include <algorithm>
#include <cctype>

namespace cr::modbrowser {
    namespace {
        constexpr std::size_t maxLinkLength = 2048;
        constexpr std::size_t maxSlugLength = 128;
        constexpr std::size_t maxCodeLength = 16;

        constexpr std::string_view sitePrefixes[] = {
            "https://couragereborn.com/mods/",
            "https://www.couragereborn.com/mods/",
            "https://preview.couragereborn.com/mods/",
        };

        bool isSlug(std::string_view text) {
            return !text.empty() && text.size() <= maxSlugLength && std::all_of(text.begin(), text.end(), [](unsigned char character) {
                return std::islower(character) || std::isdigit(character) || character == '-';
            });
        }

        bool isCode(std::string_view text) {
            return !text.empty() && text.size() <= maxCodeLength && std::all_of(text.begin(), text.end(), [](unsigned char character) {
                return std::isalnum(character) || character == '-';
            });
        }

        bool isHexDigest(std::string_view text) {
            return text.size() == 64 && std::all_of(text.begin(), text.end(), [](unsigned char character) { return std::isxdigit(character); });
        }

        std::string_view untilQuery(std::string_view text) {
            text = text.substr(0, text.find_first_of("?#"));
            while (!text.empty() && text.back() == '/')
                text.remove_suffix(1);
            return text;
        }

        int hexValue(char character) {
            if (character >= '0' && character <= '9')
                return character - '0';
            const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            return lower >= 'a' && lower <= 'f' ? lower - 'a' + 10 : -1;
        }

        std::string percentDecode(std::string_view text) {
            std::string decoded;
            for (std::size_t index = 0; index < text.size(); ++index) {
                if (text[index] == '%' && index + 2 < text.size() && hexValue(text[index + 1]) >= 0 && hexValue(text[index + 2]) >= 0) {
                    decoded.push_back(static_cast<char>(hexValue(text[index + 1]) * 16 + hexValue(text[index + 2])));
                    index += 2;
                } else {
                    decoded.push_back(text[index] == '+' ? ' ' : text[index]);
                }
            }
            return decoded;
        }

        std::string queryValue(std::string_view query, std::string_view key) {
            std::size_t start = 0;
            while (start < query.size()) {
                const std::size_t end = std::min(query.find('&', start), query.size());
                const std::string_view pair = query.substr(start, end - start);
                if (pair.size() > key.size() && pair.substr(0, key.size()) == key && pair[key.size()] == '=')
                    return percentDecode(pair.substr(key.size() + 1));
                start = end + 1;
            }
            return {};
        }

        std::optional<Link> parseArchiveLink(std::string_view query) {
            Link link{LinkKind::Archive, queryValue(query, "url"), queryValue(query, "sha256")};
            if (!link.value.starts_with("https://") || link.value.size() > maxLinkLength)
                return std::nullopt;
            if (!link.sha256.empty() && !isHexDigest(link.sha256))
                return std::nullopt;
            return link;
        }

        std::optional<Link> parseSchemeLink(std::string_view rest) {
            if (rest.starts_with("mod/")) {
                const std::string_view slug = untilQuery(rest.substr(4));
                return isSlug(slug) ? std::optional(Link{LinkKind::Mod, std::string(slug), {}}) : std::nullopt;
            }
            if (rest.starts_with("code/")) {
                const std::string_view code = untilQuery(rest.substr(5));
                return isCode(code) ? std::optional(Link{LinkKind::Code, std::string(code), {}}) : std::nullopt;
            }
            if (rest.starts_with("install?") || rest.starts_with("install/?"))
                return parseArchiveLink(rest.substr(rest.find('?') + 1));
            return std::nullopt;
        }
    }

    std::optional<Link> parseLink(std::string_view text) {
        if (text.size() > maxLinkLength)
            return std::nullopt;

        const std::string schemePrefix = std::string(linkScheme) + "://";
        if (text.starts_with(schemePrefix))
            return parseSchemeLink(text.substr(schemePrefix.size()));

        for (const std::string_view prefix: sitePrefixes) {
            if (text.starts_with(prefix)) {
                const std::string_view slug = untilQuery(text.substr(prefix.size()));
                return isSlug(slug) ? std::optional(Link{LinkKind::Mod, std::string(slug), {}}) : std::nullopt;
            }
        }
        return std::nullopt;
    }

    std::string linkArgument(int argc, char **argv) {
        const std::string schemePrefix = std::string(linkScheme) + ":";
        for (int index = 1; index < argc; ++index) {
            const std::string_view argument = argv[index] ? argv[index] : "";
            if (argument.starts_with(schemePrefix))
                return std::string(argument);
        }
        return {};
    }
}
