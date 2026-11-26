#include "cr/updater/install.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/platform/windows.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <bcrypt.h>
#include <miniz.h>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <string_view>
#include <vector>

namespace cr::updater {
    namespace fs = std::filesystem;

    namespace {
        using Json = nlohmann::json;

        fs::path updatesFolder() {
            return fs::path(Paths::GetWriteDir()) / "updates";
        }

        constexpr const char *backupSuffix = ".crold";

        struct Swap {
            fs::path target;
            fs::path backup;
        };

        fs::path markerFile() {
            return updatesFolder() / "last_update.json";
        }

        fs::path stagingFolder() {
            return updatesFolder() / "staged";
        }

        fs::path fromUtf8(std::string_view text) {
            return fs::path(std::u8string(text.begin(), text.end()));
        }

        std::string toUtf8(const fs::path &path) {
            const std::u8string text = path.generic_u8string();
            return std::string(text.begin(), text.end());
        }

        fs::path withBackupSuffix(fs::path path) {
            path += backupSuffix;
            return path;
        }

        std::string sha256Of(const fs::path &file) {
            std::ifstream in(file, std::ios::binary);
            BCRYPT_ALG_HANDLE algorithm = nullptr;
            BCRYPT_HASH_HANDLE hash = nullptr;
            if (!in || BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
                return {};

            std::string hex;
            if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
                std::vector<char> buffer(1 << 16);
                while (in) {
                    in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
                    if (in.gcount() > 0)
                        BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer.data()), static_cast<ULONG>(in.gcount()), 0);
                }

                unsigned char digest[32];
                if (BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0) {
                    for (const unsigned char byte: digest) {
                        char pair[3];
                        std::snprintf(pair, sizeof(pair), "%02x", byte);
                        hex += pair;
                    }
                }
                BCryptDestroyHash(hash);
            }
            BCryptCloseAlgorithmProvider(algorithm, 0);
            return hex;
        }

        bool isSafeEntryName(std::string_view name) {
            if (name.empty() || name.front() == '/' || name.find('\\') != std::string_view::npos || name.find(':') != std::string_view::npos)
                return false;
            for (const fs::path &part: fromUtf8(name)) {
                if (part == "..")
                    return false;
            }
            return true;
        }

        std::string sharedRoot(const std::vector<std::string> &names) {
            std::string root;
            for (const std::string &name: names) {
                const std::size_t slash = name.find('/');
                if (slash == std::string::npos)
                    return {};
                const std::string first = name.substr(0, slash + 1);
                if (root.empty())
                    root = first;
                else if (first != root)
                    return {};
            }
            return root;
        }

        bool writeEntry(mz_zip_archive &reader, mz_uint index, const fs::path &target) {
            size_t size = 0;
            void *bytes = mz_zip_reader_extract_to_heap(&reader, index, &size, 0);
            if (!bytes)
                return false;

            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            std::ofstream file(target, std::ios::binary | std::ios::trunc);
            file.write(static_cast<const char *>(bytes), static_cast<std::streamsize>(size));
            mz_free(bytes);
            return static_cast<bool>(file);
        }

        bool extractEntries(mz_zip_archive &reader, const fs::path &destination, std::string &error) {
            const mz_uint count = mz_zip_reader_get_num_files(&reader);
            std::vector<std::string> names;
            for (mz_uint index = 0; index < count; ++index) {
                mz_zip_archive_file_stat entry;
                if (!mz_zip_reader_file_stat(&reader, index, &entry)) {
                    error = "the update archive is corrupt";
                    return false;
                }
                if (!isSafeEntryName(entry.m_filename)) {
                    error = "the update archive contains an unsafe path";
                    return false;
                }
                names.emplace_back(entry.m_filename);
            }

            const std::string root = sharedRoot(names);
            for (mz_uint index = 0; index < count; ++index) {
                if (mz_zip_reader_is_file_a_directory(&reader, index))
                    continue;
                const std::string relative = names[index].substr(root.size());
                if (!writeEntry(reader, index, destination / fromUtf8(relative))) {
                    error = "could not unpack " + relative;
                    return false;
                }
            }
            return true;
        }

        bool extractZip(const fs::path &archive, const fs::path &destination, std::string &error) {
            std::error_code ec;
            fs::remove_all(destination, ec);
            fs::create_directories(destination, ec);

            FILE *file = _wfopen(archive.c_str(), L"rb");
            if (!file) {
                error = "could not open the downloaded update";
                return false;
            }

            mz_zip_archive reader{};
            const bool opened = mz_zip_reader_init_cfile(&reader, file, fs::file_size(archive, ec), 0);
            const bool extracted = opened && extractEntries(reader, destination, error);
            if (!opened)
                error = "the downloaded update is not a zip archive";
            if (opened)
                mz_zip_reader_end(&reader);
            std::fclose(file);
            return extracted;
        }

        void undoSwaps(const std::vector<Swap> &swaps) {
            for (auto swap = swaps.rbegin(); swap != swaps.rend(); ++swap) {
                std::error_code ec;
                fs::remove(swap->target, ec);
                if (!swap->backup.empty())
                    MoveFileExW(swap->backup.c_str(), swap->target.c_str(), MOVEFILE_REPLACE_EXISTING);
            }
        }

        std::string replaceFailure(const fs::path &relative) {
            std::string message = "could not replace " + toUtf8(relative);
            if (GetLastError() == ERROR_ACCESS_DENIED)
                message += ", the game folder may need administrator rights";
            return message;
        }

        bool applyStaged(const fs::path &staged, std::vector<std::string> &files, std::string &error) {
            std::error_code ec;
            std::vector<fs::path> sources;
            for (const auto &entry: fs::recursive_directory_iterator(staged, ec)) {
                if (entry.is_regular_file(ec))
                    sources.push_back(entry.path());
            }

            const fs::path launch(Paths::GetLaunchDir());
            std::vector<Swap> swaps;
            for (const fs::path &source: sources) {
                const fs::path relative = fs::relative(source, staged, ec);
                Swap swap{launch / relative, {}};
                fs::create_directories(swap.target.parent_path(), ec);

                if (fs::exists(swap.target, ec)) {
                    swap.backup = withBackupSuffix(swap.target);
                    fs::remove(swap.backup, ec);
                    if (!MoveFileExW(swap.target.c_str(), swap.backup.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                        error = replaceFailure(relative);
                        undoSwaps(swaps);
                        return false;
                    }
                }

                std::error_code moveError;
                fs::rename(source, swap.target, moveError);
                if (moveError)
                    fs::copy_file(source, swap.target, fs::copy_options::overwrite_existing, moveError);
                if (moveError) {
                    swaps.push_back(swap);
                    error = "could not write " + toUtf8(relative);
                    undoSwaps(swaps);
                    return false;
                }

                swaps.push_back(swap);
                files.push_back(toUtf8(relative));
            }
            return true;
        }

        void writeMarker(const Release &release, const std::vector<std::string> &files) {
            const Json marker = {
                {"version", release.version},
                {"name", release.name},
                {"notes", release.notes},
                {"files", files},
            };
            std::ofstream(markerFile(), std::ios::binary | std::ios::trunc) << marker.dump(2);
        }

        Json readMarker() {
            std::ifstream in(markerFile(), std::ios::binary);
            if (!in)
                return Json();
            return Json::parse(in, nullptr, false);
        }

        void removeDownloads() {
            std::error_code ec;
            fs::remove_all(stagingFolder(), ec);
            for (const auto &entry: fs::directory_iterator(updatesFolder(), ec)) {
                if (entry.path().extension() == ".zip")
                    fs::remove(entry.path(), ec);
            }
        }
    }

    bool installSupported() {
        return true;
    }

    bool installRelease(const Release &release, const net::Progress &progress, std::string &error) {
        std::error_code ec;
        fs::create_directories(updatesFolder(), ec);
        const fs::path archive = updatesFolder() / ("CourageReborn-" + release.version + ".zip");

        const bool installed = [&] {
            if (!net::download(release.assetUrl, archive, progress, error))
                return false;
            if (sha256Of(archive) != release.sha256) {
                error = "the download is damaged, its checksum does not match";
                return false;
            }
            if (!extractZip(archive, stagingFolder(), error))
                return false;

            std::vector<std::string> files;
            if (!applyStaged(stagingFolder(), files, error))
                return false;
            writeMarker(release, files);
            return true;
        }();

        removeDownloads();
        if (installed)
            LOG_INFO("installed update {}", release.version);
        else
            LOG_WARN("update {} failed: {}", release.version, error);
        return installed;
    }

    std::optional<Release> finishPreviousUpdate() {
        const Json marker = readMarker();
        removeDownloads();
        if (!marker.is_object())
            return std::nullopt;

        std::error_code ec;
        const fs::path launch(Paths::GetLaunchDir());
        for (const Json &file: marker.value("files", Json::array())) {
            if (file.is_string())
                fs::remove(withBackupSuffix(launch / fromUtf8(file.get<std::string>())), ec);
        }
        fs::remove(markerFile(), ec);

        Release release;
        release.version = marker.value("version", "");
        release.name = marker.value("name", "");
        release.notes = marker.value("notes", "");
        if (release.version != APP_VERSION)
            return std::nullopt;
        return release;
    }

    bool relaunchGame() {
        wchar_t executable[MAX_PATH];
        const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return false;

        std::wstring command = L"\"" + std::wstring(executable, length) + L"\"";
        const std::wstring folder = fs::path(Paths::GetLaunchDir()).wstring();
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        const bool started =
            CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_BREAKAWAY_FROM_JOB, nullptr, folder.c_str(), &startup, &process) ||
            CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &startup, &process);
        if (!started)
            return false;

        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return true;
    }
}
