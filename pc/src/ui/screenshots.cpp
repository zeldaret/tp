#include "cr/ui/screenshots.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/ui/game_textures.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>

namespace cr::ui::screenshots {
    namespace {
        constexpr std::string_view kThumbFolder = "thumbs";
        constexpr std::string_view kThumbPrefix = "thumbs/";
        constexpr int kThumbWidth = 480;
        constexpr char kListSeparator = '/';

        std::atomic<std::uint32_t> changes{0};
        std::mutex savedMutex;
        std::vector<std::string> savedFiles;

        std::filesystem::path toPath(std::string_view text) {
            return std::filesystem::path(std::u8string(text.begin(), text.end()));
        }

        std::string fromPath(const std::filesystem::path &path) {
            const std::u8string text = path.u8string();
            return std::string(text.begin(), text.end());
        }

        bool isScreenshotFile(std::string_view file) {
            if (file.empty() || file.front() == '.' || !file.ends_with(".png"))
                return false;
            return file.find_first_of("/\\:") == std::string_view::npos;
        }

        std::vector<std::string> hiddenFiles() {
            std::vector<std::string> files;
            const std::string &text = Config::game.hidden_menu_screenshots.value;
            size_t start = 0;
            while (start < text.size()) {
                const size_t end = std::min(text.find(kListSeparator, start), text.size());
                if (end > start)
                    files.emplace_back(text.substr(start, end - start));
                start = end + 1;
            }
            return files;
        }

        void storeHiddenFiles(const std::vector<std::string> &files) {
            std::string text;
            for (const std::string &file: files) {
                if (!text.empty())
                    text += kListSeparator;
                text += file;
            }
            if (text == Config::game.hidden_menu_screenshots.value)
                return;

            Config::game.hidden_menu_screenshots.value = text;
            Config::WriteConfig();
        }

        std::filesystem::path thumbFolder() {
            return folder() / toPath(kThumbFolder);
        }

        std::filesystem::path resolve(std::string_view path) {
            const bool thumb = path.starts_with(kThumbPrefix);
            const std::string_view file = thumb ? path.substr(kThumbPrefix.size()) : path;
            if (!isScreenshotFile(file))
                return {};

            const std::filesystem::path full = folder() / toPath(file);
            if (!thumb)
                return full;

            std::error_code ec;
            const std::filesystem::path small = thumbFolder() / toPath(file);
            return std::filesystem::is_regular_file(small, ec) ? small : full;
        }

        long long unixMillis(std::filesystem::file_time_type time) {
            const auto system = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    time - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
            return std::chrono::duration_cast<std::chrono::milliseconds>(system.time_since_epoch()).count();
        }

        std::string newFileName() {
            const auto now = std::chrono::system_clock::now();
            const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
            const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;

            std::tm local{};
#ifdef _WIN32
            localtime_s(&local, &seconds);
#else
            localtime_r(&seconds, &local);
#endif
            char stamp[32];
            std::strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", &local);

            char name[64];
            std::snprintf(name, sizeof(name), "screenshot_%s-%03d.png", stamp, static_cast<int>(millis));
            return name;
        }

        gameTextures::Image thumbnail(const gameTextures::Image &image) {
            if (image.width <= kThumbWidth)
                return image;

            const int width = kThumbWidth;
            const int height = std::max(1, image.height * width / image.width);
            gameTextures::Image thumb{width, height, std::vector<std::uint8_t>(static_cast<size_t>(width) * height * 4)};

            for (int row = 0; row < height; ++row) {
                const int top = row * image.height / height;
                const int bottom = std::max(top + 1, (row + 1) * image.height / height);
                for (int column = 0; column < width; ++column) {
                    const int left = column * image.width / width;
                    const int right = std::max(left + 1, (column + 1) * image.width / width);
                    unsigned sums[4] = {};
                    for (int sourceRow = top; sourceRow < bottom; ++sourceRow) {
                        for (int sourceColumn = left; sourceColumn < right; ++sourceColumn) {
                            const std::uint8_t *pixel = &image.rgba[(static_cast<size_t>(sourceRow) * image.width + sourceColumn) * 4];
                            for (int channel = 0; channel < 4; ++channel)
                                sums[channel] += pixel[channel];
                        }
                    }

                    const unsigned count = static_cast<unsigned>((bottom - top) * (right - left));
                    std::uint8_t *out = &thumb.rgba[(static_cast<size_t>(row) * width + column) * 4];
                    for (int channel = 0; channel < 4; ++channel)
                        out[channel] = static_cast<std::uint8_t>(sums[channel] / count);
                }
            }
            return thumb;
        }

        bool writeFile(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes) {
            if (bytes.empty())
                return false;

            std::filesystem::path partial = path;
            partial += ".part";
            {
                std::ofstream file(partial, std::ios::binary | std::ios::trunc);
                if (!file)
                    return false;
                file.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
                if (!file)
                    return false;
            }

            std::error_code ec;
            std::filesystem::rename(partial, path, ec);
            return !ec;
        }

        void writeScreenshot(gameTextures::Image image) {
            for (size_t index = 3; index < image.rgba.size(); index += 4)
                image.rgba[index] = 0xFF;

            std::error_code ec;
            std::filesystem::create_directories(thumbFolder(), ec);

            const std::string file = newFileName();
            writeFile(thumbFolder() / toPath(file), gameTextures::encodePng(thumbnail(image)));
            if (!writeFile(folder() / toPath(file), gameTextures::encodePng(image))) {
                LOG_WARN("failed to save screenshot {}", file);
                return;
            }

            LOG_INFO("saved screenshot {}", file);
            {
                const std::lock_guard<std::mutex> lock(savedMutex);
                savedFiles.push_back(file);
            }
            changes.fetch_add(1);
        }
    }

    std::filesystem::path folder() {
        return Paths::UserDirFolder(SCREENSHOTS_FOLDERNAME);
    }

    std::vector<Entry> list() {
        const std::vector<std::string> hidden = hiddenFiles();
        std::vector<Entry> entries;
        std::error_code ec;
        for (const auto &item: std::filesystem::directory_iterator(folder(), ec)) {
            if (!item.is_regular_file(ec))
                continue;

            std::string file = fromPath(item.path().filename());
            if (!isScreenshotFile(file))
                continue;

            const bool inMenu = std::find(hidden.begin(), hidden.end(), file) == hidden.end();
            entries.push_back({std::move(file), unixMillis(item.last_write_time(ec)), item.file_size(ec), inMenu});
        }

        std::sort(entries.begin(), entries.end(), [](const Entry &left, const Entry &right) {
            return left.timestamp != right.timestamp ? left.timestamp > right.timestamp : left.file > right.file;
        });
        return entries;
    }

    bool read(std::string_view path, std::vector<std::uint8_t> &png) {
        png.clear();
        const std::filesystem::path source = resolve(path);
        if (source.empty())
            return false;

        std::ifstream file(source, std::ios::binary | std::ios::ate);
        if (!file)
            return false;

        const std::streamoff size = file.tellg();
        if (size <= 0)
            return false;

        png.resize(static_cast<size_t>(size));
        file.seekg(0);
        file.read(reinterpret_cast<char *>(png.data()), size);
        return static_cast<bool>(file);
    }

    bool exists(std::string_view path) {
        const std::filesystem::path source = resolve(path);
        std::error_code ec;
        return !source.empty() && std::filesystem::is_regular_file(source, ec);
    }

    bool remove(std::string_view file) {
        if (!isScreenshotFile(file))
            return false;

        std::error_code ec;
        std::filesystem::remove(thumbFolder() / toPath(file), ec);
        const bool removed = std::filesystem::remove(folder() / toPath(file), ec);
        if (!removed) {
            LOG_WARN("failed to delete screenshot {}", std::string(file));
            return false;
        }

        std::vector<std::string> hidden = hiddenFiles();
        std::erase(hidden, std::string(file));
        storeHiddenFiles(hidden);
        changes.fetch_add(1);
        return true;
    }

    void setInMenu(std::string_view file, bool inMenu) {
        if (!isScreenshotFile(file))
            return;

        std::vector<std::string> hidden = hiddenFiles();
        std::erase_if(hidden, [file](const std::string &name) { return name == file || !exists(name); });
        if (!inMenu && exists(file))
            hidden.emplace_back(file);
        storeHiddenFiles(hidden);
        changes.fetch_add(1);
    }

    void store(int width, int height, std::vector<std::uint8_t> rgba) {
        if (width <= 0 || height <= 0 || rgba.size() < static_cast<size_t>(width) * height * 4)
            return;

        std::thread(writeScreenshot, gameTextures::Image{width, height, std::move(rgba)}).detach();
    }

    std::uint32_t revision() {
        return changes.load();
    }

    std::vector<std::string> takeSaved() {
        const std::lock_guard<std::mutex> lock(savedMutex);
        return std::exchange(savedFiles, {});
    }
}
