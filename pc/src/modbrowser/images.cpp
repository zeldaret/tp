#include "cr/modbrowser/images.hpp"
#include "cr/core/paths.hpp"
#include "cr/modbrowser/api.hpp"
#include "cr/modbrowser/task_queue.hpp"
#include "cr/net/http.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <set>
#include <utility>

namespace cr::modbrowser::images {
    namespace {
        namespace fs = std::filesystem;

        constexpr std::string_view kSuffix = ".jpg";
        constexpr std::string_view kMediaPrefix = "https://media.linifadomra.com/";
        constexpr int allowedWidths[] = {384, 640, 1080};
        constexpr std::uint64_t maxImageBytes = 8u << 20;
        constexpr std::uintmax_t maxCacheBytes = 64u << 20;
        constexpr std::size_t parallelDownloads = 3;

        struct Request {
            std::string mediaUrl;
            int width = 0;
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
            std::snprintf(name, sizeof(name), "%016llx.jpg", static_cast<unsigned long long>(hash));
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
            path.remove_suffix(kSuffix.size());
            const std::size_t slash = path.find('/');
            if (slash == std::string_view::npos)
                return std::nullopt;

            Request request;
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
            if (saved)
                fs::rename(partial, target, ec);
            if (!saved || ec) {
                fs::remove(partial, ec);
                LOG_WARN("mod image {} failed: {}", request.mediaUrl, error.empty() ? "not an image" : error);
            } else {
                pruneCache();
            }

            std::lock_guard lock(stateMutex);
            pending.erase(path);
            if (saved)
                finished.push_back(path);
            else
                failed.insert(path);
        }
    }

    bool handles(std::string_view path) {
        return path.starts_with(kPrefix) && path.ends_with(kSuffix);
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
