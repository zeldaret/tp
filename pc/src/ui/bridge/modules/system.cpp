#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/mod/texture_pack.hpp"
#include "cr/ui/themes/paths.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();


#include <SDL3/SDL.h>

#include <cctype>
#include <cstdio>
#include <filesystem>

namespace cr::ui::bridge {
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

        bool isWebUrl(std::string url) {
            for (char &c: url)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return url.starts_with("http://") || url.starts_with("https://");
        }

        void openUrl(const std::string &url) {
            if (!SDL_OpenURL(url.c_str()))
                LOG_WARN("failed to open {}: {}", url, SDL_GetError());
        }

        void openFolder(const std::filesystem::path &folder) {
            Paths::EnsureDirectory(folder);
            std::error_code ec;
            const std::filesystem::path absolute = std::filesystem::absolute(folder, ec);
            openUrl(fileUrl(ec ? folder : absolute));
        }

        class System final : public Module {
        public:
            System() {
                on("system/open", &System::open);
            }

        private:
            static void open(const Json &message) {
                const std::string target = message.value("target", "");
                const std::filesystem::path mods = Paths::UserDirFolder(Config::paths.mods_folder.value);

                if (target == "url")
                    openWebUrl(message.value("url", ""));
                else if (target == "saves")
                    openFolder(Paths::UserDirFolder(Config::paths.save_folder.value));
                else if (target == "mods")
                    openFolder(mods);
                else if (target == "texturepacks")
                    openFolder(texpack::getRootDir());
                else if (target == "themes")
                    openFolder(themes::userDir());
                else
                    LOG_WARN("system/open: unknown target {}", target);
            }

            static void openWebUrl(const std::string &url) {
                if (isWebUrl(url))
                    openUrl(url);
                else
                    LOG_WARN("system/open: refusing {}", url);
            }
        };

        CR_BRIDGE_MODULE(System)
    } // namespace
} // namespace cr::ui::bridge
