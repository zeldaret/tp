#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/mod/texture_pack.hpp"
#include "cr/ui/screenshots.hpp"
#include "cr/ui/themes/paths.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();


#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif
#include <fmt/format.h>
#include <fmt/args.h>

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

        class System final : public Module {
        public:
            System() {
                on("system/open", &System::open);
                on("system/log", &System::log);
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
                else if (target == "screenshots")
                    openFolder(screenshots::folder());
                else
                    LOG_WARN("system/open: unknown target {}", target);
            }

            enum class TSLogLevel {
                Debug = 0,
                Info = 1,
                Warn = 2,
                Error = 3
            };

            static void log(const Json &message) {
                const auto level = message.value("level", TSLogLevel::Info);
                const auto &values = message.at("values");

                if (values.empty())
                    return;

                fmt::dynamic_format_arg_store<fmt::format_context> args;

                for (size_t i = 1; i < values.size(); ++i) {
                    const auto &v = values[i];

                    if (v.is_boolean())
                        args.push_back(v.get<bool>());
                    else if (v.is_number_integer())
                        args.push_back(v.get<int64_t>());
                    else if (v.is_number_float())
                        args.push_back(v.get<double>());
                    else if (v.is_string())
                        args.push_back(v.get<std::string>());
                    else
                        args.push_back(v.dump());
                }

                const auto formatted = fmt::vformat(
                    values[0].get<std::string>(), args
                );

                switch (level) {
                    case TSLogLevel::Debug: LOG_DEBUG("{}", formatted); break;
                    case TSLogLevel::Info:  LOG_INFO("{}", formatted);  break;
                    case TSLogLevel::Warn:  LOG_WARN("{}", formatted);  break;
                    case TSLogLevel::Error: LOG_ERROR("{}", formatted); break;
                }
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
