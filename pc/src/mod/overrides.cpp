#include "cr/mod/overrides.hpp"

#include "cr/boot/assets/setup.hpp"
#include "cr/mod/api/assets_override.hpp"
#include "cr/mod/registry.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "esfa/interface/registry.hpp"
#include "esfa/processing/binary/reader.hpp"
#include "esfa/processing/binary/writer.hpp"
#include "esfa/processing/stream/memory_stream.hpp"
#include "gcesfa/compression/yaz0.hpp"
#include "gcesfa/context.hpp"
#include "gcesfa/formats/archives/rarc.hpp"

#include <rainfall/utility/helpers.hpp>
#include <dolphin/dvd.h>
#include "cr/core/paths.hpp"

#include <algorithm>
#include <any>
#include <array>
#include <atomic>
#include <cctype>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>

namespace cr::mod {
    std::string normalizeVirtualPath(std::string_view vpath) {
        std::string s(vpath);
        for (char &c : s) {
            if (c == '\\') c = '/';
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        while (!s.empty() && s.front() == '/') s.erase(s.begin());
        if (s.starts_with("files/")) s.erase(0, 6);
        return s;
    }
}

extern "C" const char *DVDGetPathFromEntrynum(s32 entryNum);

namespace cr::mod::overrides {
    namespace {
        namespace fs = std::filesystem;

        using gcesfa::formats::RarcArchive;
        using gcesfa::formats::RarcFileEntry;

        constexpr std::uint8_t kEntryDirectory = 0x02;
        constexpr std::uint8_t kEntryCompressed = 0x04;
        constexpr std::uint8_t kEntryYaz0 = 0x80;

        constexpr std::array<std::string_view, 6> kMagics = {"J3D1", "J3D2", "RARC", "MESG", "FONT", "JPAC"};

        struct Source {
            fs::path path;
            std::string modId;
        };

        struct Stamp {
            fs::path path;
            fs::file_time_type time{};
            std::uintmax_t size = 0;
            bool exists = false;
        };

        struct Built {
            std::vector<Stamp> stamps;
            Bytes bytes;
        };

        enum class Order {
            Unknown,
            Big,
            Native,
        };

        std::mutex sMutex;
        std::unordered_map<std::string, Source> sFiles;
        std::unordered_map<std::string, std::map<std::string, Source> > sMembers;
        std::unordered_map<std::string, Built> sBuilt;
        std::atomic<bool> sStale{true};
        int sListener = 0;

        std::string lowerAscii(std::string_view text) {
            std::string out(text);
            std::transform(out.begin(), out.end(), out.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        std::string pathString(const fs::path &path) {
            const std::u8string generic = path.generic_u8string();
            return std::string(generic.begin(), generic.end());
        }

        std::string extensionOf(std::string_view name) {
            const std::size_t slash = name.find_last_of('/');
            const std::size_t dot = name.rfind('.');
            if (dot == std::string_view::npos || (slash != std::string_view::npos && dot < slash) || dot + 1 >= name.
                size())
                return {};
            return lowerAscii(name.substr(dot + 1));
        }

        bool isArchiveName(std::string_view lowered) {
            const std::string extension = extensionOf(lowered);
            return extension == "arc" || extension == "szs" || extension == "rarc";
        }

        std::string gameKey(std::string_view gamePath) {
            std::string key = lowerAscii(gamePath);
            std::replace(key.begin(), key.end(), '\\', '/');
            while (!key.empty() && key.front() == '/')
                key.erase(key.begin());
            if (key.starts_with("files/"))
                key.erase(0, 6);
            return key;
        }

        std::string join(const std::vector<std::string> &parts, std::size_t begin, std::size_t end) {
            std::string out;
            for (std::size_t i = begin; i < end; ++i) {
                if (!out.empty())
                    out += '/';
                out += parts[i];
            }
            return out;
        }

        void addOverride(const fs::path &relative, const fs::path &file, const std::string &modId) {
            std::vector<std::string> parts;
            for (const fs::path &part: relative)
                parts.push_back(lowerAscii(pathString(part)));
            if (parts.empty())
                return;

            std::size_t archive = parts.size();
            for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
                if (isArchiveName(parts[i])) {
                    archive = i;
                    break;
                }
            }

            if (archive < parts.size()) {
                const std::string key = join(parts, 0, archive + 1);
                const std::string member = join(parts, archive + 1, parts.size());
                auto &members = sMembers[key];
                const auto [it, inserted] = members.try_emplace(member, Source{file, modId});
                if (!inserted)
                    LOG_WARN("mod {}: override of {}/{} is shadowed by mod {}", modId, key, member, it->second.modId);
                return;
            }

            const std::string key = join(parts, 0, parts.size());
            const auto [it, inserted] = sFiles.try_emplace(key, Source{file, modId});
            if (!inserted)
                LOG_WARN("mod {}: override of {} is shadowed by mod {}", modId, key, it->second.modId);
        }

        void scanMod(const registry::Record &record) {
            const fs::path root = record.dir / "assets" / "overrides";
            std::error_code ec;
            if (!fs::is_directory(root, ec))
                return;

            for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                std::error_code typeEc;
                if (!it->is_regular_file(typeEc))
                    continue;
                addOverride(it->path().lexically_relative(root), it->path(), record.info.id);
            }
        }

        void rescan() {
            sFiles.clear();
            sMembers.clear();
            sBuilt.clear();
            for (const auto &[key, path, modId]: api::AssetsOverrideManager::instance().snapshot())
                addOverride(fs::path(key), fs::path(path), modId);
            for (const registry::Record &record: registry::snapshot()) {
                if (!record.info.enabled || !record.loaded)
                    continue;
                scanMod(record);
            }
            sStale.store(false, std::memory_order_release);

            std::size_t members = 0;
            for (const auto &[key, entries]: sMembers)
                members += entries.size();
            if (!sFiles.empty() || members > 0)
                LOG_INFO("mod overrides: {} file(s) and {} archive member(s) in {} archive(s)", sFiles.size(), members,
                     sMembers.size());
        }

        void ensureListener() {
            if (sListener == 0)
                sListener = subscribeChanged([] { invalidate(); });
        }

        Stamp stampOf(const fs::path &path) {
            Stamp stamp;
            stamp.path = path;
            std::error_code ec;
            stamp.size = fs::file_size(path, ec);
            if (ec)
                return stamp;
            stamp.time = fs::last_write_time(path, ec);
            stamp.exists = !ec;
            return stamp;
        }

        bool current(const std::vector<Stamp> &stamps) {
            for (const Stamp &stamp: stamps) {
                const Stamp now = stampOf(stamp.path);
                if (now.exists != stamp.exists || now.size != stamp.size || now.time != stamp.time)
                    return false;
            }
            return true;
        }

        bool readFile(const fs::path &path, std::vector<std::uint8_t> &out) {
            std::ifstream file(path, std::ios::binary);
            if (!file)
                return false;
            file.seekg(0, std::ios::end);
            const std::streamoff size = file.tellg();
            if (size < 0)
                return false;
            file.seekg(0, std::ios::beg);
            out.resize(static_cast<std::size_t>(size));
            file.read(reinterpret_cast<char *>(out.data()), size);
            return static_cast<bool>(file) || file.gcount() == size;
        }

        Order byteOrder(const std::vector<std::uint8_t> &bytes) {
            if (bytes.size() < 4)
                return Order::Unknown;
            const std::string head(bytes.begin(), bytes.begin() + 4);
            const std::string reversed(head.rbegin(), head.rend());
            for (const std::string_view magic: kMagics) {
                if (head == magic)
                    return Order::Big;
                if (reversed == magic)
                    return Order::Native;
            }
            return Order::Unknown;
        }

        std::string j3dFormat(std::string_view magic) {
            if (magic == "bmd3" || magic == "bdl4" || magic == "bdl3")
                return "bmd";
            if (magic == "btk1")
                return "btk";
            if (magic == "bck1")
                return "bck";
            if (magic == "brk1")
                return "brk";
            if (magic == "bpk1")
                return "bpk";
            if (magic == "btp1")
                return "btp";
            if (magic == "bca1")
                return "bca";
            if (magic == "bva1")
                return "bva";
            if (magic == "blk1")
                return "blk";
            return {};
        }

        bool swappable(const std::string &format) {
            return !format.empty() && cr::assets::registry.ContainsReader(format) &&
                   cr::assets::registry.ContainsWriter(format);
        }

        std::string formatOf(std::string_view name, const std::vector<std::uint8_t> &bytes) {
            const std::string extension = extensionOf(name);
            if (swappable(extension))
                return extension;
            if (bytes.size() >= 4 && std::string(bytes.begin(), bytes.begin() + 4) == "RARC")
                return "arc";
            if (bytes.size() >= 8 && std::string(bytes.begin(), bytes.begin() + 3) == "J3D") {
                const std::string format = j3dFormat(std::string(bytes.begin() + 4, bytes.begin() + 8));
                if (swappable(format))
                    return format;
            }
            return {};
        }

        std::vector<std::uint8_t> toNative(std::string_view name, std::vector<std::uint8_t> bytes,
                                           const fs::path &source) {
            if (gcesfa::compression::IsYaz0(bytes))
                bytes = gcesfa::compression::DecompressYaz0(bytes);
            if (byteOrder(bytes) == Order::Native)
                return bytes;

            const std::string format = formatOf(name, bytes);
            if (format.empty())
                return bytes;

            auto inStream = std::make_shared<esfa::stream::MemoryStream>(bytes);
            esfa::binary::Reader reader(inStream);
            reader.SetEndianness(esfa::bit::Endianness::Big);

            esfa::interface::AssetMeta meta;
            meta.name = format;
            meta.offset = 0;
            meta.size = static_cast<std::uint32_t>(bytes.size());
            meta.sourceFile = source;

            std::any ctx = gcesfa::GcContext{&cr::assets::registry};
            auto parsed = cr::assets::registry.Parse(format, reader, meta, ctx);

            auto outStream = std::make_shared<esfa::stream::MemoryStream>();
            esfa::binary::Writer writer(outStream);
            writer.SetEndianness(esfa::bit::Endianness::Native);
            cr::assets::registry.Export(format, writer, parsed, ctx);
            writer.Close();
            return outStream->GetBuffer();
        }

        std::shared_ptr<RarcArchive> parseArchive(const std::vector<std::uint8_t> &bytes, const fs::path &source) {
            auto inStream = std::make_shared<esfa::stream::MemoryStream>(bytes);
            esfa::binary::Reader reader(inStream);
            reader.SetEndianness(esfa::bit::Endianness::Big);

            esfa::interface::AssetMeta meta;
            meta.name = "arc";
            meta.offset = 0;
            meta.size = static_cast<std::uint32_t>(bytes.size());
            meta.sourceFile = source;

            std::any ctx{};
            return std::static_pointer_cast<RarcArchive>(cr::assets::registry.Parse("arc", reader, meta, ctx));
        }

        std::vector<std::uint8_t> writeArchive(const std::shared_ptr<RarcArchive> &archive) {
            auto outStream = std::make_shared<esfa::stream::MemoryStream>();
            esfa::binary::Writer writer(outStream);
            writer.SetEndianness(esfa::bit::Endianness::Native);
            std::any ctx{};
            cr::assets::registry.Export("arc", writer, archive, ctx);
            writer.Close();
            return outStream->GetBuffer();
        }

        std::unordered_map<std::string, std::size_t> memberIndex(const RarcArchive &archive) {
            std::unordered_map<std::string, std::size_t> index;
            if (archive.nodes.empty())
                return index;

            std::vector<std::string> prefixes(archive.nodes.size());
            std::vector<bool> seen(archive.nodes.size(), false);
            std::vector<std::size_t> queue{0};
            seen[0] = true;

            for (std::size_t q = 0; q < queue.size(); ++q) {
                const std::size_t node = queue[q];
                const auto &directory = archive.nodes[node];
                const std::size_t first = directory.firstFileIndex;
                const std::size_t last = (std::min)(first + directory.numEntries, archive.fileEntries.size());
                for (std::size_t i = first; i < last; ++i) {
                    const RarcFileEntry &entry = archive.fileEntries[i];
                    const std::string name = lowerAscii(entry.name);
                    if ((entry.typeFlags & kEntryDirectory) != 0) {
                        if (name == "." || name == ".." || entry.dataOffset >= archive.nodes.size() || seen[entry.
                                dataOffset])
                            continue;
                        seen[entry.dataOffset] = true;
                        prefixes[entry.dataOffset] = prefixes[node] + name + "/";
                        queue.push_back(entry.dataOffset);
                        continue;
                    }
                    index.emplace(prefixes[node] + name, i);
                }
            }
            return index;
        }

        std::string modList(const std::set<std::string> &mods) {
            std::string out;
            for (const std::string &id: mods) {
                if (!out.empty())
                    out += ", ";
                out += id;
            }
            return out;
        }

        fs::path diskPath(std::string_view gamePath) {
            const std::string full = rainfall::utils::getFullPath(std::string(gamePath));
            return fs::path(std::u8string(full.begin(), full.end()));
        }

        Bytes buildFile(const std::string &key, const Source &source) {
            std::vector<std::uint8_t> bytes;
            if (!readFile(source.path, bytes)) {
                LOG_WARN("mod {}: could not read override {}", source.modId, pathString(source.path));
                return {};
            }
            bytes = toNative(key, std::move(bytes), source.path);
            LOG_INFO("mod overrides: {} served from mod {}", key, source.modId);
            return std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes));
        }

        Bytes buildArchive(std::string_view gamePath, const std::string &key,
                           const std::map<std::string, Source> &members,
                           const Source *whole) {
            std::vector<std::uint8_t> base;
            fs::path basePath;
            std::set<std::string> mods;
            if (whole) {
                basePath = whole->path;
                if (!readFile(basePath, base)) {
                    LOG_WARN("mod {}: could not read override {}", whole->modId, pathString(basePath));
                    return {};
                }
                base = toNative(key, std::move(base), basePath);
                mods.insert(whole->modId);
            } else {
                basePath = diskPath(gamePath);
                if (!readFile(basePath, base)) {
                    LOG_WARN("mod overrides: could not read {} to apply member overrides", pathString(basePath));
                    return {};
                }
            }

            const std::shared_ptr<RarcArchive> archive = parseArchive(base, basePath);
            if (!archive || archive->isU8 || !archive->rawPassthrough.empty()) {
                LOG_WARN("mod overrides: {} is not a RARC archive, member overrides ignored", key);
                return whole ? std::make_shared<const std::vector<std::uint8_t>>(std::move(base)) : Bytes{};
            }

            const auto index = memberIndex(*archive);
            const std::string rootPrefix = archive->nodes.empty()
                                               ? std::string()
                                               : lowerAscii(archive->nodes[0].name) + "/";
            std::size_t applied = 0;

            for (const auto &[member, source]: members) {
                auto found = index.find(member);
                if (found == index.end() && !rootPrefix.empty() && member.starts_with(rootPrefix))
                    found = index.find(member.substr(rootPrefix.size()));
                if (found == index.end()) {
                    LOG_WARN("mod {}: {} has no member {}, override ignored", source.modId, key, member);
                    continue;
                }

                std::vector<std::uint8_t> data;
                if (!readFile(source.path, data)) {
                    LOG_WARN("mod {}: could not read override {}", source.modId, pathString(source.path));
                    continue;
                }
                try {
                    data = toNative(member, std::move(data), source.path);
                } catch (const std::exception &e) {
                    LOG_WARN("mod {}: override {}/{} could not be converted: {}", source.modId, key, member, e.what());
                    continue;
                }

                RarcFileEntry &entry = archive->fileEntries[found->second];
                entry.SetOwned(std::move(data));
                entry.dataSize = static_cast<std::uint32_t>(entry.data.size());
                entry.typeFlags &= static_cast<std::uint8_t>(~(kEntryCompressed | kEntryYaz0));
                mods.insert(source.modId);
                ++applied;
            }

            if (applied == 0) {
                if (!whole)
                    return {};
                LOG_INFO("mod overrides: {} served from mod {}", key, whole->modId);
                return std::make_shared<const std::vector<std::uint8_t>>(std::move(base));
            }

            std::vector<std::uint8_t> bytes = writeArchive(archive);
            LOG_INFO("mod overrides: {} rebuilt with {} member override(s) from {}", key, applied, modList(mods));
            return std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes));
        }
    }

    Bytes load(std::string_view gamePath) {
        if (gamePath.empty())
            return {};

        std::lock_guard<std::mutex> lock(sMutex);
        ensureListener();
        if (sStale.load(std::memory_order_acquire))
            rescan();
        if (sFiles.empty() && sMembers.empty())
            return {};

        const std::string key = gameKey(gamePath);
        const auto file = sFiles.find(key);
        const auto members = sMembers.find(key);
        if (file == sFiles.end() && members == sMembers.end())
            return {};

        if (const auto built = sBuilt.find(key); built != sBuilt.end() && current(built->second.stamps))
            return built->second.bytes;

        Built built;
        built.stamps.push_back(stampOf(file != sFiles.end() ? file->second.path : diskPath(gamePath)));
        if (members != sMembers.end()) {
            for (const auto &[member, source]: members->second)
                built.stamps.push_back(stampOf(source.path));
        }

        try {
            if (members != sMembers.end())
                built.bytes = buildArchive(gamePath, key, members->second,
                                           file != sFiles.end() ? &file->second : nullptr);
            else
                built.bytes = buildFile(key, file->second);
        } catch (const std::exception &e) {
            LOG_ERROR("mod overrides: {} could not be built, the original is used: {}", key, e.what());
            built.bytes = {};
        }

        Bytes bytes = built.bytes;
        sBuilt[key] = std::move(built);
        return bytes;
    }

    bool rawFilePath(std::string_view gamePath, std::string &out) {
        if (gamePath.empty())
            return false;

        std::lock_guard<std::mutex> lock(sMutex);
        ensureListener();
        if (sStale.load(std::memory_order_acquire))
            rescan();
        if (sFiles.empty())
            return false;

        const std::string key = gameKey(gamePath);
        const auto file = sFiles.find(key);
        if (file == sFiles.end() || sMembers.find(key) != sMembers.end())
            return false;

        const std::string extension = extensionOf(key);
        if (isArchiveName(key) || swappable(extension))
            return false;

        std::error_code ec;
        if (!fs::is_regular_file(file->second.path, ec))
            return false;
        out = pathString(file->second.path);
        return true;
    }

    BOOL fastOpen(s32 entryNum, DVDFileInfo *info) {
        const char *gamePath = DVDGetPathFromEntrynum(entryNum);
        std::string real;
        if (gamePath && rawFilePath(gamePath, real)) {
            if (FILE *fp = pc_fopen(real.c_str(), "rb")) {
                if (fseek(fp, 0, SEEK_END) == 0) {
                    const long size = ftell(fp);
                    if (size >= 0 && fseek(fp, 0, SEEK_SET) == 0) {
                        *info = {};
                        info->startAddr = 0;
                        info->length = static_cast<u32>(size);
                        info->pcFileHandle = fp;
                        return TRUE;
                    }
                }
                fclose(fp);
            }
        }
        return DVDFastOpen(entryNum, info);
    }

    Bytes read(std::string_view gamePath) {
        if (Bytes served = load(gamePath))
            return served;
        if (gamePath.empty())
            return {};
        const fs::path resolved = fs::weakly_canonical(diskPath(gamePath));
        const fs::path dvdFiles = fs::weakly_canonical(diskPath(""));
        std::string resolvedStr = resolved.generic_string();
        std::string dvdFilesStr = dvdFiles.generic_string();
        if (!dvdFilesStr.empty() && dvdFilesStr.back() != '/')
            dvdFilesStr += '/';
        if (resolvedStr.size() < dvdFilesStr.size() ||
            resolvedStr.compare(0, dvdFilesStr.size(), dvdFilesStr) != 0) {
            LOG_WARN("Assets.read: path '{}' escapes the DVD root, rejected", gamePath);
            return {};
        }
        std::vector<std::uint8_t> bytes;
        if (!readFile(resolved, bytes))
            return {};
        bytes = toNative(gamePath, std::move(bytes), resolved);
        return std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes));
    }

    void invalidate() {
        sStale.store(true, std::memory_order_relaxed);
    }
}
