#include "cr/platform/common/privacy.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include "cr/core/platform/windows.hpp"
#endif

namespace cr::platform::common::privacy {
    namespace {
        constexpr std::string_view kHomeMark = "<home>";
        constexpr std::string_view kUserMark = "<user>";

        char sHome[512];
        char sUser[256];
        bool sRemembered = false;

        struct Match {
            std::size_t length = 0;
            std::string_view mark;
        };

        void readHome() {
#ifdef _WIN32
            wchar_t wide[512];
            const DWORD length = GetEnvironmentVariableW(L"USERPROFILE", wide, 512);
            if (length > 0 && length < 512)
                WideCharToMultiByte(CP_UTF8, 0, wide, -1, sHome, sizeof(sHome), nullptr, nullptr);
#elif !defined(__SWITCH__) && !defined(__ANDROID__) && !PLATFORM_IOS
            if (const char *home = std::getenv("HOME"))
                std::snprintf(sHome, sizeof(sHome), "%s", home);
#endif
        }

        void trimSeparators(char *path) {
            std::size_t length = std::strlen(path);
            while (length > 0 && (path[length - 1] == '/' || path[length - 1] == '\\'))
                path[--length] = '\0';
        }

        bool isWordCharacter(char character) {
            const auto code = static_cast<unsigned char>(character);
            return code >= 0x80 || code == '_' || (code >= '0' && code <= '9') || (code >= 'a' && code <= 'z') || (code >= 'A' && code <= 'Z');
        }

        char comparable(char character) {
#ifdef _WIN32
            if (character >= 'A' && character <= 'Z')
                return static_cast<char>(character - 'A' + 'a');
#endif
            return character == '\\' ? '/' : character;
        }

        bool startsWith(std::string_view text, std::string_view wanted) {
            if (wanted.empty() || text.size() < wanted.size())
                return false;
            for (std::size_t index = 0; index < wanted.size(); ++index) {
                if (comparable(text[index]) != comparable(wanted[index]))
                    return false;
            }
            return text.size() == wanted.size() || !isWordCharacter(text[wanted.size()]);
        }

        Match matchAt(std::string_view text, std::size_t start) {
            const std::string_view rest = text.substr(start);
            if (startsWith(rest, sHome))
                return {std::strlen(sHome), kHomeMark};
            const bool wordStart = start == 0 || !isWordCharacter(text[start - 1]);
            if (wordStart && startsWith(rest, sUser))
                return {std::strlen(sUser), kUserMark};
            return {};
        }

        template<typename Write>
        void redactInto(std::string_view text, const Write &write) {
            std::size_t start = 0;
            while (start < text.size()) {
                const Match match = matchAt(text, start);
                if (match.length > 0) {
                    write(match.mark);
                    start += match.length;
                } else {
                    write(text.substr(start, 1));
                    ++start;
                }
            }
        }
    }

    void rememberUser() {
        if (sRemembered)
            return;
        sRemembered = true;

        readHome();
        trimSeparators(sHome);
        const char *slash = std::strrchr(sHome, '/');
        const char *backslash = std::strrchr(sHome, '\\');
        const char *separator = slash > backslash ? slash : backslash;
        if (separator && std::strcmp(separator + 1, "root") != 0)
            std::snprintf(sUser, sizeof(sUser), "%s", separator + 1);
    }

    void writeRedacted(Output &output, std::string_view text) {
        redactInto(text, [&output](std::string_view piece) { output.put(piece); });
    }

    std::string redact(std::string_view text) {
        std::string clean;
        redactInto(text, [&clean](std::string_view piece) { clean += piece; });
        return clean;
    }
}
