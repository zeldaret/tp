#include "cr/modbrowser/archive.hpp"

#include <miniz.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <set>
#include <string_view>

namespace cr::modbrowser {
    namespace {
        namespace fs = std::filesystem;
        using Json = nlohmann::json;

        constexpr std::size_t manifestMaxBytes = 1u << 20;

        std::FILE *openForReading(const fs::path &file) {
#ifdef _WIN32
            return _wfopen(file.c_str(), L"rb");
#else
            return std::fopen(file.c_str(), "rb");
#endif
        }

        bool isSafeEntryName(std::string_view name) {
            if (name.empty() || name.front() == '/' || name.find('\\') != std::string_view::npos || name.find(':') != std::string_view::npos)
                return false;
            std::size_t start = 0;
            while (start <= name.size()) {
                const std::size_t end = std::min(name.find('/', start), name.size());
                if (name.substr(start, end - start) == "..")
                    return false;
                start = end + 1;
            }
            return true;
        }

        std::string firstSegment(std::string_view name) {
            return std::string(name.substr(0, name.find('/')));
        }

        bool isHiddenSegment(std::string_view segment) {
            return segment.empty() || segment.front() == '.' || segment == "__MACOSX";
        }

        std::string sharedFolder(const std::vector<std::string> &names) {
            std::set<std::string> topLevel;
            bool folderOnly = true;
            for (const std::string &name: names) {
                const std::string segment = firstSegment(name);
                if (isHiddenSegment(segment))
                    continue;
                topLevel.insert(segment);
                if (name.size() == segment.size())
                    folderOnly = false;
            }
            return topLevel.size() == 1 && folderOnly ? *topLevel.begin() + "/" : std::string();
        }

        std::vector<std::string> jsonStrings(const Json &object, const char *key) {
            std::vector<std::string> strings;
            const auto it = object.find(key);
            if (it == object.end() || !it->is_array())
                return strings;
            for (const Json &item: *it) {
                if (item.is_string())
                    strings.push_back(item.get<std::string>());
            }
            return strings;
        }

        std::string jsonString(const Json &object, const char *key) {
            const auto it = object.find(key);
            return it != object.end() && it->is_string() ? it->get<std::string>() : std::string();
        }

        bool readManifest(mz_zip_archive &reader, const std::string &folder, Manifest &manifest, std::string &error) {
            for (const char *fileName: {"mod.json", "manifest.json"}) {
                const std::string path = folder + fileName;
                const int index = mz_zip_reader_locate_file(&reader, path.c_str(), nullptr, 0);
                if (index < 0)
                    continue;

                mz_zip_archive_file_stat entry{};
                if (!mz_zip_reader_file_stat(&reader, static_cast<mz_uint>(index), &entry) || entry.m_uncomp_size > manifestMaxBytes) {
                    error = std::string(fileName) + " in the archive is too large";
                    return false;
                }

                std::size_t size = 0;
                void *bytes = mz_zip_reader_extract_to_heap(&reader, static_cast<mz_uint>(index), &size, 0);
                if (!bytes) {
                    error = "could not read " + std::string(fileName) + " from the archive";
                    return false;
                }
                const Json document = Json::parse(static_cast<const char *>(bytes), static_cast<const char *>(bytes) + size, nullptr, false);
                mz_free(bytes);

                if (!document.is_object()) {
                    error = std::string(fileName) + " in the archive is not valid JSON";
                    return false;
                }
                manifest.id = jsonString(document, "id");
                manifest.name = jsonString(document, "name");
                manifest.version = jsonString(document, "version");
                manifest.hostVersion = jsonString(document, "hostVersion");
                manifest.engineVersion = jsonString(document, "engineVersion");
                manifest.dependencies = jsonStrings(document, "dependencies");
                if (manifest.dependencies.empty())
                    manifest.dependencies = jsonStrings(document, "depends");
                manifest.conflicts = jsonStrings(document, "conflicts");
                if (manifest.id.empty()) {
                    error = std::string(fileName) + " in the archive has no id";
                    return false;
                }
                return true;
            }
            error = "the archive has no mod.json, so it is not a mod";
            return false;
        }

        bool inspectEntries(mz_zip_archive &reader, Manifest &manifest, std::string &error) {
            const mz_uint count = mz_zip_reader_get_num_files(&reader);
            std::vector<std::string> names;
            for (mz_uint index = 0; index < count; ++index) {
                mz_zip_archive_file_stat entry{};
                if (!mz_zip_reader_file_stat(&reader, index, &entry)) {
                    error = "the archive is damaged";
                    return false;
                }
                if (!isSafeEntryName(entry.m_filename)) {
                    error = "the archive contains an unsafe path: " + std::string(entry.m_filename);
                    return false;
                }
                names.emplace_back(entry.m_filename);
            }
            return readManifest(reader, sharedFolder(names), manifest, error);
        }
    }

    bool inspectArchive(const fs::path &file, Manifest &manifest, std::string &error) {
        std::FILE *handle = openForReading(file);
        if (!handle) {
            error = "could not open the downloaded file";
            return false;
        }

        std::error_code ec;
        mz_zip_archive reader{};
        const bool opened = mz_zip_reader_init_cfile(&reader, handle, fs::file_size(file, ec), 0);
        const bool inspected = opened && inspectEntries(reader, manifest, error);
        if (opened)
            mz_zip_reader_end(&reader);
        else
            error = "the download is not a zip archive";
        std::fclose(handle);
        return inspected;
    }
}
