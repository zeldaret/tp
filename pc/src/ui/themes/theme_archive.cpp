#include "cr/ui/themes/archive.hpp"

#include "cr/ui/themes/manifest.hpp"
#include "cr/ui/themes/paths.hpp"
#include "cr/ui/themes/theme.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <miniz.h>

#include <cstdint>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace cr::ui::themes {
    namespace {
        namespace fs = std::filesystem;

        constexpr std::string_view kPartialSuffix = ".partial";

        std::string unpackKey(const fs::path &archive) {
            std::error_code ec;
            const auto size = fs::file_size(archive, ec);
            const auto stamp = static_cast<long long>(fs::last_write_time(archive, ec).time_since_epoch().count());
            return utf8FromPath(archive.stem()) + "-" + std::to_string(size) + "-" + std::to_string(stamp);
        }

        fs::path rootWithin(const fs::path &dir) {
            std::error_code ec;
            if (fs::is_regular_file(dir / kManifest, ec))
                return dir;

            std::vector<fs::path> children;
            for (const auto &entry: fs::directory_iterator(dir, ec)) {
                if (entry.is_directory(ec))
                    children.push_back(entry.path());
            }
            return children.size() == 1 ? children.front() : dir;
        }

        bool readFile(const fs::path &path, std::vector<std::uint8_t> &out) {
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            if (!file)
                return false;
            const std::streamoff size = file.tellg();
            if (size <= 0)
                return false;
            out.resize(static_cast<size_t>(size));
            file.seekg(0);
            file.read(reinterpret_cast<char *>(out.data()), size);
            return static_cast<bool>(file);
        }

        bool isSafeEntryName(std::string_view name) {
            if (name.find('\\')!= std::string_view::npos || name.find(':') != std::string_view::npos)
                return false;
            return isInsideTheme(name);
        }

        bool writeEntry(mz_zip_archive &reader, mz_uint index, const fs::path &target) {
            size_t size = 0;
            void *bytes = mz_zip_reader_extract_to_heap(&reader, index, &size, 0);
            if (!bytes)
                return false;

            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            std::ofstream file(target, std::ios::binary);
            file.write(static_cast<const char *>(bytes), static_cast<std::streamsize>(size));
            mz_free(bytes);
            return static_cast<bool>(file);
        }

        bool extractEntries(mz_zip_archive &reader, const fs::path &destination, std::string &error) {
            const mz_uint count = mz_zip_reader_get_num_files(&reader);
            for (mz_uint index = 0; index < count; ++index) {
                mz_zip_archive_file_stat entry;
                if (!mz_zip_reader_file_stat(&reader, index, &entry)) {
                    error = "corrupt archive";
                    return false;
                }

                const std::string_view name = entry.m_filename;
                if (!isSafeEntryName(name)) {
                    error = "unsafe entry name " + std::string(name);
                    return false;
                }

                const fs::path target = destination / pathFromUtf8(name);
                if (mz_zip_reader_is_file_a_directory(&reader, index)) {
                    std::error_code ec;
                    fs::create_directories(target, ec);
                } else if (!writeEntry(reader, index, target)) {
                    error = "cannot unpack " + std::string(name);
                    return false;
                }
            }
            return true;
        }

        bool extractZip(const fs::path &archive, const fs::path &destination, std::string &error) {
            std::vector<std::uint8_t> data;
            if (!readFile(archive, data)) {
                error = "cannot read the archive";
                return false;
            }

            mz_zip_archive reader{};
            if (!mz_zip_reader_init_mem(&reader, data.data(), data.size(), 0)) {
                error = "not a zip archive";
                return false;
            }

            const bool extracted = extractEntries(reader, destination, error);
            mz_zip_reader_end(&reader);
            return extracted;
        }
    }

    std::optional<fs::path> unpack(const fs::path &archive) {
        const fs::path target = unpackDir() / unpackKey(archive);
        std::error_code ec;
        if (fs::is_directory(target, ec))
            return rootWithin(target);

        fs::path staging = target;
        staging += kPartialSuffix;
        fs::remove_all(staging, ec);

        std::string error;
        if (!extractZip(archive, staging, error)) {
            LOG_WARN("theme archive {} could not be unpacked: {}", archive.string(), error);
            fs::remove_all(staging, ec);
            return std::nullopt;
        }

        fs::rename(staging, target, ec);
        if (ec) {
            LOG_WARN("theme archive {} could not be moved into place: {}", archive.string(), ec.message());
            fs::remove_all(staging, ec);
            return std::nullopt;
        }
        return rootWithin(target);
    }

    void pruneUnpacked() {
        std::set<std::string> current;
        for (const fs::path &archive: archivesIn(userDir()))
            current.insert(unpackKey(archive));

        std::error_code ec;
        for (const fs::path &path: sortedEntries(unpackDir())) {
            if (!current.contains(utf8FromPath(path.filename())))
                fs::remove_all(path, ec);
        }
    }
}
