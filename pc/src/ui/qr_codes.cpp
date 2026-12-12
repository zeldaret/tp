#include "cr/ui/qr_codes.hpp"

#include <miniz.h>
#include <qrcodegen.hpp>

#include <algorithm>
#include <map>
#include <mutex>
#include <optional>
#include <string>

namespace cr::ui::qrCodes {
    namespace {
        constexpr std::string_view kSuffix = ".png";
        constexpr int moduleSize = 8;
        constexpr int quietModules = 4;
        constexpr std::size_t maxCached = 32;
        constexpr std::uint8_t dark[4] = {0x0a, 0x0f, 0x0a, 0xff};
        constexpr std::uint8_t light[4] = {0xf4, 0xec, 0xd2, 0xff};

        std::mutex cacheMutex;
        std::map<std::string, std::vector<std::uint8_t>, std::less<>> cache;

        int hexValue(char character) {
            if (character >= '0' && character <= '9')
                return character - '0';
            if (character >= 'a' && character <= 'f')
                return character - 'a' + 10;
            return -1;
        }

        std::optional<std::string> decodeHex(std::string_view hex) {
            if (hex.empty() || hex.size() % 2 != 0)
                return std::nullopt;
            std::string text;
            for (std::size_t index = 0; index < hex.size(); index += 2) {
                const int high = hexValue(hex[index]);
                const int low = hexValue(hex[index + 1]);
                if (high < 0 || low < 0)
                    return std::nullopt;
                text.push_back(static_cast<char>(high * 16 + low));
            }
            return text;
        }

        std::vector<std::uint8_t> renderPng(const std::string &text) {
            const qrcodegen::QrCode code = qrcodegen::QrCode::encodeText(text.c_str(), qrcodegen::QrCode::Ecc::MEDIUM);
            const int modules = code.getSize() + quietModules * 2;
            const int side = modules * moduleSize;

            std::vector<std::uint8_t> pixels(static_cast<std::size_t>(side) * side * 4);
            for (int y = 0; y < side; ++y) {
                for (int x = 0; x < side; ++x) {
                    const bool filled = code.getModule(x / moduleSize - quietModules, y / moduleSize - quietModules);
                    std::copy_n(filled ? dark : light, 4, &pixels[(static_cast<std::size_t>(y) * side + x) * 4]);
                }
            }

            std::size_t length = 0;
            void *png = tdefl_write_image_to_png_file_in_memory_ex(pixels.data(), side, side, 4, &length, MZ_BEST_SPEED, MZ_FALSE);
            if (!png)
                return {};
            std::vector<std::uint8_t> bytes(static_cast<const std::uint8_t *>(png), static_cast<const std::uint8_t *>(png) + length);
            mz_free(png);
            return bytes;
        }
    }

    bool handles(std::string_view path) {
        return path.starts_with(kPrefix) && path.ends_with(kSuffix);
    }

    bool read(std::string_view path, std::vector<std::uint8_t> &png) {
        if (!handles(path))
            return false;

        std::lock_guard lock(cacheMutex);
        if (const auto cached = cache.find(path); cached != cache.end()) {
            png = cached->second;
            return !png.empty();
        }

        const std::optional<std::string> text = decodeHex(path.substr(kPrefix.size(), path.size() - kPrefix.size() - kSuffix.size()));
        if (!text)
            return false;

        try {
            png = renderPng(*text);
        } catch (const qrcodegen::data_too_long &) {
            png.clear();
        }
        if (cache.size() >= maxCached)
            cache.clear();
        cache.emplace(std::string(path), png);
        return !png.empty();
    }
}
