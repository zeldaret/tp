#include "cr/ui/open_folder.hpp"

#include "cr/core/paths.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif

#include <cctype>
#include <cstdio>

namespace cr::ui {
    namespace {
        bool keepInFileUrl(unsigned char c) {
#ifdef _WIN32
            if (c >= 0x80)
                return true;
#endif
            if (c < 0x80 && std::isalnum(c))
                return true;
            return c == '/' || c == ':' || c == '-' || c == '.' || c == '_' || c == '~';
        }

        std::string fileUrl(const std::filesystem::path &path) {
            const std::u8string generic = path.generic_u8string();
            std::string url = "file://";
            if (generic.empty() || generic.front() != u8'/')
                url += '/';
            for (const char8_t ch: generic) {
                const auto c = static_cast<unsigned char>(ch);
                if (keepInFileUrl(c)) {
                    url += static_cast<char>(c);
                    continue;
                }
                char escaped[4];
                std::snprintf(escaped, sizeof(escaped), "%%%02X", c);
                url += escaped;
            }
            return url;
        }
    }

    void openUrl(const std::string &url) {
#ifdef __SWITCH__
        LOG_WARN("cannot open {} on Switch", url);
#else
        if (!SDL_OpenURL(url.c_str()))
            LOG_WARN("failed to open {}: {}", url, SDL_GetError());
#endif
    }

    void openFolder(const std::filesystem::path &folder) {
        Paths::EnsureDirectory(folder);
        std::error_code ec;
        const std::filesystem::path absolute = std::filesystem::absolute(folder, ec);
        openUrl(fileUrl(ec ? folder : absolute));
    }
}
