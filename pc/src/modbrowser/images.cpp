#include "cr/modbrowser/images.hpp"
#include "cr/core/paths.hpp"
#include "cr/modbrowser/api.hpp"
#include "cr/modbrowser/task_queue.hpp"
#include "cr/net/http.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#pragma clang diagnostic pop

namespace cr::modbrowser::images {
    namespace {
        namespace fs = std::filesystem;

        constexpr std::string_view kSuffix = ".jpg";
        constexpr std::string_view kRoundSuffix = ".png";
        constexpr std::string_view kRoundMarker = ".r";
        constexpr std::string_view kMediaPrefix = "https://media.linifadomra.com/";
        constexpr int allowedWidths[] = {384, 640, 1080};
        constexpr std::uint64_t maxImageBytes = 8u << 20;
        constexpr std::uintmax_t maxCacheBytes = 64u << 20;
        constexpr std::size_t parallelDownloads = 3;

        struct Request {
            std::string mediaUrl;
            int width = 0;
            bool rounded = false;
            int radiusPermille = 0;
            bool roundBottom = false;
        };

        std::mutex stateMutex;
        std::set<std::string, std::less<>> pending;
        std::set<std::string, std::less<>> failed;
        std::vector<std::string> finished;
        TaskQueue downloads[parallelDownloads];
        std::size_t nextDownload = 0;

        fs::path cacheFolder() {
            return fs::path(Paths::GetWriteDir()) / "cache" / "mod-images";
        }

        fs::path cacheFile(std::string_view path) {
            std::uint64_t hash = 14695981039346656037ull;
            for (const unsigned char character: path) {
                hash ^= character;
                hash *= 1099511628211ull;
            }
            char name[32];
            std::snprintf(name, sizeof(name), "%016llx%s", static_cast<unsigned long long>(hash), path.ends_with(kRoundSuffix) ? ".png" : ".jpg");
            return cacheFolder() / name;
        }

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

        std::optional<Request> parsePath(std::string_view path) {
            path.remove_prefix(kPrefix.size());
            const bool rounded = path.ends_with(kRoundSuffix);
            path.remove_suffix(rounded ? kRoundSuffix.size() : kSuffix.size());
            int radiusPermille = 0;
            bool roundBottom = false;
            if (rounded) {
                const std::size_t marker = path.rfind(kRoundMarker);
                if (marker == std::string_view::npos)
                    return std::nullopt;
                const std::string_view spec = path.substr(marker + kRoundMarker.size());
                radiusPermille = std::atoi(std::string(spec).c_str());
                roundBottom = spec.ends_with('b');
                path.remove_suffix(path.size() - marker);
            }
            const std::size_t slash = path.find('/');
            if (slash == std::string_view::npos)
                return std::nullopt;

            Request request;
            request.rounded = rounded;
            request.radiusPermille = radiusPermille;
            request.roundBottom = roundBottom;
            request.width = std::atoi(std::string(path.substr(0, slash)).c_str());
            const std::optional<std::string> mediaUrl = decodeHex(path.substr(slash + 1));
            if (!mediaUrl || !mediaUrl->starts_with(kMediaPrefix) || std::ranges::find(allowedWidths, request.width) == std::end(allowedWidths))
                return std::nullopt;
            request.mediaUrl = *mediaUrl;
            return request;
        }

        bool readFile(const fs::path &file, std::vector<std::uint8_t> &bytes) {
            std::ifstream in(file, std::ios::binary | std::ios::ate);
            if (!in)
                return false;
            const std::streamoff size = in.tellg();
            if (size <= 0)
                return false;
            bytes.resize(static_cast<std::size_t>(size));
            in.seekg(0);
            in.read(reinterpret_cast<char *>(bytes.data()), size);
            return static_cast<bool>(in);
        }

        bool looksLikeImage(const fs::path &file) {
            std::ifstream in(file, std::ios::binary);
            unsigned char magic[2] = {};
            in.read(reinterpret_cast<char *>(magic), sizeof(magic));
            return in && ((magic[0] == 0xFF && magic[1] == 0xD8) || (magic[0] == 0x89 && magic[1] == 'P'));
        }

        bool roundCorners(const fs::path &source, const fs::path &target, int radiusPermille, bool roundBottom) {
            int width = 0;
            int height = 0;
            int channels = 0;
            stbi_uc *pixels = stbi_load(source.string().c_str(), &width, &height, &channels, 4);
            if (!pixels)
                return false;

            const float radius = std::min(static_cast<float>(width) * static_cast<float>(radiusPermille) / 1000.0f, static_cast<float>(std::min(width, height)) * 0.5f);
            const float halfWidth = static_cast<float>(width) * 0.5f;
            const float halfHeight = static_cast<float>(height) * 0.5f;
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    const float qx = std::abs(static_cast<float>(x) + 0.5f - halfWidth) - halfWidth + radius;
                    const float centeredY = static_cast<float>(y) + 0.5f - halfHeight;
                    const float qy = (roundBottom ? std::abs(centeredY) : std::min(centeredY, 0.0f) * -1.0f) - halfHeight + radius;
                    const float outside = std::sqrt(std::max(qx, 0.0f) * std::max(qx, 0.0f) + std::max(qy, 0.0f) * std::max(qy, 0.0f));
                    const float distance = outside + std::min(std::max(qx, qy), 0.0f) - radius;
                    const float coverage = std::clamp(0.5f - distance, 0.0f, 1.0f);
                    stbi_uc &alpha = pixels[(static_cast<std::size_t>(y) * width + x) * 4 + 3];
                    alpha = static_cast<stbi_uc>(static_cast<float>(alpha) * coverage);
                }
            }

            const bool written = stbi_write_png(target.string().c_str(), width, height, 4, pixels, width * 4) != 0;
            stbi_image_free(pixels);
            return written;
        }

        void pruneCache() {
            std::error_code ec;
            std::vector<fs::directory_entry> files;
            std::uintmax_t total = 0;
            for (const fs::directory_entry &entry: fs::directory_iterator(cacheFolder(), ec)) {
                if (entry.is_regular_file(ec)) {
                    total += entry.file_size(ec);
                    files.push_back(entry);
                }
            }
            if (total <= maxCacheBytes)
                return;

            std::sort(files.begin(), files.end(), [](const fs::directory_entry &left, const fs::directory_entry &right) {
                std::error_code leftEc;
                std::error_code rightEc;
                return left.last_write_time(leftEc) < right.last_write_time(rightEc);
            });
            for (const fs::directory_entry &file: files) {
                if (total <= maxCacheBytes)
                    break;
                total -= file.file_size(ec);
                fs::remove(file.path(), ec);
            }
        }

        void fetch(const std::string &path, const Request &request) {
            const fs::path target = cacheFile(path);
            fs::path partial = target;
            partial += ".part";

            std::error_code ec;
            fs::create_directories(cacheFolder(), ec);
            std::string error;
            const auto capped = [](std::uint64_t received, std::uint64_t total) { return received <= maxImageBytes && total <= maxImageBytes; };
            const bool saved = net::download(imageUrl(request.mediaUrl, request.width), partial, capped, error) && looksLikeImage(partial);
            bool converted = true;
            if (saved && request.rounded) {
                converted = roundCorners(partial, target, request.radiusPermille, request.roundBottom);
                fs::remove(partial, ec);
            } else if (saved) {
                fs::rename(partial, target, ec);
            }
            if (!saved || !converted || ec) {
                fs::remove(partial, ec);
                LOG_WARN("mod image {} failed: {}", request.mediaUrl, error.empty() ? "not an image" : error);
            } else {
                pruneCache();
            }

            std::lock_guard lock(stateMutex);
            pending.erase(path);
            if (saved && converted)
                finished.push_back(path);
            else
                failed.insert(path);
        }
    }

    bool handles(std::string_view path) {
        return path.starts_with(kPrefix) && (path.ends_with(kSuffix) || path.ends_with(kRoundSuffix));
    }

    bool read(std::string_view path, std::vector<std::uint8_t> &bytes) {
        if (!handles(path))
            return false;
        if (readFile(cacheFile(path), bytes))
            return true;

        const std::optional<Request> request = parsePath(path);
        if (!request)
            return false;

        std::lock_guard lock(stateMutex);
        if (failed.contains(path) || pending.contains(path))
            return false;
        pending.emplace(path);
        nextDownload = (nextDownload + 1) % parallelDownloads;
        downloads[nextDownload].push([path = std::string(path), request = *request] { fetch(path, request); });
        return false;
    }

    std::vector<std::string> takeFinished() {
        std::lock_guard lock(stateMutex);
        return std::exchange(finished, {});
    }

    void shutdown() {
        for (TaskQueue &queue: downloads)
            queue.stop();
    }
}
