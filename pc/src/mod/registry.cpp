#include "cr/mod/registry.hpp"

#include "cr/mod/host.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

#include <petrichor/petrichor_version.hpp>
#include <rainfall/render/texture/texture_pack.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <fstream>
#include <map>
#include <queue>
#include <sstream>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

namespace cr::mod::registry {
    namespace fs = std::filesystem;

    namespace {
        struct StoredState {
            bool enabled = true;
            int loadOrder = 0;
        };

        constexpr int kStateVersion = 1;

        std::vector<Record> sRecords;
        std::vector<Record> sRejected;
        std::map<std::string, StoredState, std::less<> > sStored;

        fs::path statePath() {
            return host().dataRoot() / "mods.json";
        }

        std::string pathString(const fs::path &path) {
            const std::u8string generic = path.generic_u8string();
            return std::string(generic.begin(), generic.end());
        }

        Record *findRecord(std::string_view id) {
            const auto it = std::find_if(sRecords.begin(), sRecords.end(),
                                         [id](const Record &record) { return record.info.id == id; });
            return it == sRecords.end() ? nullptr : &*it;
        }

        void sortRecords() {
            sortMods(sRecords);
        }

        void normalize() {
            sortRecords();
            for (std::size_t i = 0; i < sRecords.size(); ++i) {
                sRecords[i].info.loadOrder = static_cast<int>(i);
                sStored[sRecords[i].info.id] = {sRecords[i].info.enabled, sRecords[i].info.loadOrder};
            }
        }

        int nextLoadOrder() {
            int next = 0;
            for (const Record &record: sRecords)
                next = (std::max)(next, record.info.loadOrder + 1);
            return next;
        }

        bool isUnder(const fs::path &path, const fs::path &root) {
            const fs::path relative = path.lexically_normal().lexically_relative(root.lexically_normal());
            return !relative.empty() && *relative.begin() != ".." && *relative.begin() != ".";
        }

        std::string_view entryName(std::string_view entry) {
            return entry.empty() ? std::string_view("main.luau") : entry;
        }

        bool entryExists(const fs::path &dir, std::string_view entry) {
            std::error_code ec;
            return fs::is_regular_file(dir / std::string(entryName(entry)), ec);
        }

        Kind kindOf(std::string_view kind, std::string_view entry, const fs::path &dir) {
            if (kind == "code")
                return Kind::Code;
            if (kind == "mixed")
                return Kind::Mixed;
            return entryExists(dir, entry) ? Kind::Code : Kind::Asset;
        }

        Kind kindOf(const PetrichorManifest &manifest, const fs::path &dir) {
            return kindOf(manifest.kind, manifest.entry, dir);
        }

        void resolveSource(Record &record) {
            record.source.clear();
            record.archive = false;
            record.sourceAmbiguous = false;

            const fs::path &extractRoot = host().extractRoot();
            if (!isUnder(record.dir, extractRoot)) {
                record.source = record.dir;
                return;
            }

            record.archive = true;
            const fs::path stem = *record.dir.lexically_normal().lexically_relative(extractRoot.lexically_normal()).
                    begin();
            std::vector<fs::path> candidates;
            for (const char *extension: {".crm", ".zip"}) {
                fs::path candidate = host().modsRoot() / stem;
                candidate += extension;
                std::error_code ec;
                if (fs::is_regular_file(candidate, ec))
                    candidates.push_back(std::move(candidate));
            }

            if (candidates.size() == 1) {
                record.source = candidates.front();
            } else if (candidates.size() > 1) {
                record.sourceAmbiguous = true;
                LOG_WARN("mod {} has both {}.crm and {}.zip in the mods folder", record.info.id, stem.string(),
                         stem.string());
            }
        }

        std::string completeUtf8(std::string_view text) {
            std::size_t lead = text.size();
            std::size_t continuation = 0;
            while (lead > 0 && continuation < 3 && (static_cast<unsigned char>(text[lead - 1]) & 0xC0) == 0x80) {
                --lead;
                ++continuation;
            }
            if (lead == 0)
                return std::string(text);

            const unsigned char first = static_cast<unsigned char>(text[lead - 1]);
            std::size_t length = 0;
            if ((first & 0xE0) == 0xC0)
                length = 2;
            else if ((first & 0xF0) == 0xE0)
                length = 3;
            else if ((first & 0xF8) == 0xF0)
                length = 4;

            if (length > continuation + 1)
                return std::string(text.substr(0, lead - 1));
            return std::string(text);
        }

        void fillInfo(Record &record, const PetrichorManifest &manifest);

        bool readFile(const fs::path &path, std::string &out) {
            std::ifstream file(path, std::ios::binary);
            if (!file)
                return false;
            std::ostringstream buffer;
            buffer << file.rdbuf();
            out = buffer.str();
            return true;
        }

        bool writeAtomically(const fs::path &path, const std::string &content) {
            fs::path temp = path;
            temp += ".tmp";
            {
                std::ofstream file(temp, std::ios::binary | std::ios::trunc);
                if (!file) {
                    LOG_ERROR("could not open {} for writing", temp.string());
                    return false;
                }
                file.write(content.data(), static_cast<std::streamsize>(content.size()));
                if (!file) {
                    LOG_ERROR("could not write {}", temp.string());
                    return false;
                }
            }

            std::error_code ec;
            fs::rename(temp, path, ec);
            if (!ec)
                return true;

            LOG_WARN("rename {} failed: {}, copying instead", path.string(), ec.message());
            fs::copy_file(temp, path, fs::copy_options::overwrite_existing, ec);
            std::error_code removeEc;
            fs::remove(temp, removeEc);
            if (ec) {
                LOG_ERROR("could not write {}: {}", path.string(), ec.message());
                return false;
            }
            return true;
        }


        using Version = std::array<int, 3>;

        enum class ManifestStatus {
            Missing,
            Invalid,
            Ok,
        };

        struct ManifestFields {
            std::string file;
            std::string id;
            std::string name;
            std::string author;
            std::string version;
            std::string description;
            std::string kind;
            std::string type;
            std::string entry;
            std::string hostVersion;
            std::string engineVersion;
            std::vector<std::string> dependencies;
        };

        Version parseVersion(std::string_view text) {
            Version version{};
            const char *it = text.data();
            const char *end = text.data() + text.size();
            for (int &part: version) {
                const auto [next, ec] = std::from_chars(it, end, part);
                if (ec != std::errc() || next == end || *next != '.')
                    break;
                it = next + 1;
            }
            return version;
        }

        bool versionValid(const Version &version) {
            return version != Version{};
        }

        std::string lowerAscii(std::string text) {
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        bool isArchiveName(const fs::path &path) {
            const std::string extension = lowerAscii(pathString(path.extension()));
            return extension == ".crm" || extension == ".zip";
        }

        bool isHiddenName(const fs::path &path) {
            const std::string name = pathString(path.filename());
            return !name.empty() && name.front() == '.';
        }

        std::vector<fs::path> visibleEntries(const fs::path &dir) {
            std::vector<fs::path> entries;
            std::error_code ec;
            for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
                const std::string name = pathString(it->path().filename());
                if (!name.empty() && (name.front() == '.' || name == "__MACOSX"))
                    continue;
                entries.push_back(it->path());
            }
            return entries;
        }

        std::optional<fs::path> extractedDirOf(const fs::path &archive) {
            const fs::path base = host().extractRoot() / archive.stem();
            std::error_code ec;
            if (!fs::is_directory(base, ec))
                return std::nullopt;
            const std::vector<fs::path> entries = visibleEntries(base);
            if (entries.empty())
                return std::nullopt;
            if (entries.size() == 1 && fs::is_directory(entries.front(), ec))
                return entries.front().lexically_normal();
            return base.lexically_normal();
        }

        bool isLoadedEntry(const fs::path &entry, bool archive) {
            const fs::path normal = entry.lexically_normal();
            const fs::path extracted = (host().extractRoot() / entry.stem()).lexically_normal();
            for (const Record &record: sRecords) {
                if (!archive && !record.archive && record.dir == normal)
                    return true;
                if (archive && record.archive && (record.dir == extracted || isUnder(record.dir, extracted)))
                    return true;
            }
            return false;
        }

        std::string jsonString(const rapidjson::Value &object, const char *key) {
            const auto it = object.FindMember(key);
            if (it == object.MemberEnd() || !it->value.IsString())
                return {};
            return std::string(it->value.GetString(), it->value.GetStringLength());
        }

        ManifestStatus readManifestFields(const fs::path &dir, ManifestFields &out) {
            std::string content;
            out.file = "mod.json";
            if (!readFile(dir / out.file, content)) {
                out.file = "manifest.json";
                if (!readFile(dir / out.file, content))
                    return ManifestStatus::Missing;
            }

            rapidjson::Document doc;
            doc.Parse(content.data(), content.size());
            if (doc.HasParseError() || !doc.IsObject())
                return ManifestStatus::Invalid;

            out.id = jsonString(doc, "id");
            out.name = jsonString(doc, "name");
            out.author = jsonString(doc, "author");
            out.version = jsonString(doc, "version");
            out.description = jsonString(doc, "desc");
            if (out.description.empty())
                out.description = jsonString(doc, "description");
            out.kind = jsonString(doc, "kind");
            out.type = jsonString(doc, "type");
            out.entry = jsonString(doc, "entry");
            out.hostVersion = jsonString(doc, "hostVersion");
            out.engineVersion = jsonString(doc, "engineVersion");

            const auto parseDeps = [&](const char *key) {
                const auto it = doc.FindMember(key);
                if (it != doc.MemberEnd() && it->value.IsArray()) {
                    for (const auto &elem: it->value.GetArray()) {
                        if (elem.IsString())
                            out.dependencies.emplace_back(elem.GetString(), elem.GetStringLength());
                    }
                }
            };
            parseDeps("dependencies");
            if (out.dependencies.empty())
                parseDeps("depends");

            return ManifestStatus::Ok;
        }

        bool isScriptType(std::string_view type) {
            return type == "luau" || type == "lua" || type == "script";
        }

        std::string rejectionReason(Record &record) {
            ModInfo &info = record.info;
            if (record.archive) {
                const std::optional<fs::path> dir = extractedDirOf(record.source);
                if (!dir)
                    return "Could not extract the archive";
                record.dir = *dir;
            } else {
                record.dir = record.source;
            }

            ManifestFields manifest;
            const ManifestStatus status = readManifestFields(record.dir, manifest);
            if (status == ManifestStatus::Missing)
                return "No mod.json or manifest.json found";
            if (status == ManifestStatus::Invalid)
                return manifest.file + " is not valid JSON";

            info.id = manifest.id;
            info.name = manifest.name;
            info.author = manifest.author;
            info.version = manifest.version;
            info.description = manifest.description;
            info.dependencies = manifest.dependencies;
            info.kind = kindOf(manifest.kind, manifest.entry, record.dir);
            if (manifest.id.empty())
                return manifest.file + " has no id";

            const Version engine = parseVersion(PETRICHOR_VERSION_STRING);
            if (versionValid(engine) && !manifest.engineVersion.empty() && parseVersion(manifest.engineVersion) >
                engine)
                return "Requires Petrichor " + manifest.engineVersion + ", this build has " + PETRICHOR_VERSION_STRING;

            const Version app = parseVersion(host().version());
            if (versionValid(app) && !manifest.hostVersion.empty() && parseVersion(manifest.hostVersion) > app)
                return "Requires " + std::string(host().project_name()) + " " + manifest.hostVersion + ", this is " +
                       host().version();

            if (!manifest.type.empty() && !isScriptType(manifest.type) && manifest.type != "asset" && manifest.type !=
                "mixed")
                return "Unsupported mod type " + manifest.type;

            const std::string kind = manifest.kind.empty()
                                         ? (isScriptType(manifest.type) ? "code" : "asset")
                                         : manifest.kind;
            const std::string type = manifest.type.empty() ? (kind == "code" ? "luau" : "asset") : manifest.type;
            if (type != "asset" && kind != "asset" && !entryExists(record.dir, manifest.entry))
                return "Entry file " + std::string(entryName(manifest.entry)) + " is missing";

            if (findRecord(manifest.id))
                return "Another mod with id " + manifest.id + " is already loaded";

            return "Failed to load, check the log";
        }

        bool idTaken(std::string_view id) {
            if (id.empty() || findRecord(id))
                return true;
            return std::any_of(sRejected.begin(), sRejected.end(),
                               [id](const Record &record) { return record.info.id == id; });
        }

        void scanRejected() {
            const std::vector<Record> previous = std::move(sRejected);
            sRejected.clear();

            const fs::path &root = host().modsRoot();
            std::error_code ec;
            if (!fs::is_directory(root, ec))
                return;

            std::vector<fs::path> entries;
            for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                const fs::path &path = it->path();
                if (isHiddenName(path))
                    continue;
                const bool archive = isArchiveName(path);
                std::error_code typeEc;
                if (!archive && (!it->is_directory(typeEc) || lowerAscii(pathString(path.filename())) ==
                                 RF_TEXPACK_SUBDIR))
                    continue;
                if (!isLoadedEntry(path, archive))
                    entries.push_back(path.lexically_normal());
            }
            std::sort(entries.begin(), entries.end());

            for (const fs::path &entry: entries) {
                Record record;
                record.source = entry;
                record.archive = isArchiveName(entry);
                record.loaded = false;
                record.info.enabled = false;
                record.info.rootPath = pathString(entry);
                record.info.error = rejectionReason(record);

                const std::string fileName = pathString(entry.filename());
                if (idTaken(record.info.id))
                    record.info.id = idTaken(fileName) ? record.info.rootPath : fileName;
                if (record.info.name.empty())
                    record.info.name = fileName;
                record.info.loadOrder = static_cast<int>(sRecords.size() + sRejected.size());

                const bool reported = std::any_of(previous.begin(), previous.end(), [&record](const Record &old) {
                    return old.source == record.source && old.info.error == record.info.error;
                });
                if (!reported)
                    LOG_WARN("mod {} was not loaded: {}", fileName, record.info.error);
                sRejected.push_back(std::move(record));
            }
        }

        void fillInfo(Record &record, const PetrichorManifest &manifest) {
            ModInfo &info = record.info;
            info.id = manifest.id;
            info.name = completeUtf8(manifest.name[0] ? manifest.name : manifest.id);
            info.author = completeUtf8(manifest.author);
            info.version = completeUtf8(manifest.version);
            info.description = manifest.desc;
            info.conflicts = manifest.conflicts;
            record.dir = fs::path(manifest.dir).lexically_normal();
            info.kind = kindOf(manifest, record.dir);
            resolveSource(record);
            info.rootPath = pathString(record.source.empty() ? record.dir : record.source);

            ManifestFields fields;
            if (readManifestFields(record.dir, fields) == ManifestStatus::Ok) {
                info.dependencies = std::move(fields.dependencies);
            }
        }
    }

    void loadState() {
        sStored.clear();

        std::string content;
        if (!readFile(statePath(), content))
            return;

        rapidjson::Document doc;
        doc.Parse(content.data(), content.size());
        if (doc.HasParseError() || !doc.IsObject()) {
            fs::path badPath = statePath();
            badPath += ".bad";
            std::error_code ec;
            fs::rename(statePath(), badPath, ec);
            if (ec)
                LOG_WARN("{} is not valid json, mod state reset, could not keep a copy: {}", statePath().string(),
                     ec.message());
            else
                LOG_WARN("{} is not valid json, mod state reset, old file kept as {}", statePath().string(),
                     badPath.string());
            return;
        }

        const auto mods = doc.FindMember("mods");
        if (mods == doc.MemberEnd() || !mods->value.IsObject())
            return;

        for (const auto &member: mods->value.GetObject()) {
            if (!member.value.IsObject())
                continue;
            StoredState state;
            const auto enabled = member.value.FindMember("enabled");
            if (enabled != member.value.MemberEnd() && enabled->value.IsBool())
                state.enabled = enabled->value.GetBool();
            const auto loadOrder = member.value.FindMember("loadOrder");
            if (loadOrder != member.value.MemberEnd() && loadOrder->value.IsInt())
                state.loadOrder = (std::max)(0, loadOrder->value.GetInt());
            sStored[std::string(member.name.GetString(), member.name.GetStringLength())] = state;
        }
    }

    bool saveState() {
        rapidjson::StringBuffer buffer;
        rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
        writer.StartObject();
        writer.Key("version");
        writer.Int(kStateVersion);
        writer.Key("mods");
        writer.StartObject();
        for (const auto &[id, state]: sStored) {
            writer.Key(id.data(), static_cast<rapidjson::SizeType>(id.size()));
            writer.StartObject();
            writer.Key("enabled");
            writer.Bool(state.enabled);
            writer.Key("loadOrder");
            writer.Int(state.loadOrder);
            writer.EndObject();
        }
        writer.EndObject();
        writer.EndObject();

        std::string content(buffer.GetString(), buffer.GetSize());
        content += '\n';
        return writeAtomically(statePath(), content);
    }

    std::vector<std::string> refresh(const std::vector<PetrichorManifest> &manifests) {
        std::vector<std::string> added;
        std::vector<Record> next;
        next.reserve(manifests.size());

        for (const PetrichorManifest &manifest: manifests) {
            const auto duplicate = std::find_if(next.begin(), next.end(),
                                                [&manifest](const Record &record) {
                                                    return record.info.id == manifest.id;
                                                });
            if (duplicate != next.end()) {
                LOG_WARN("duplicate mod id {}: {} is ignored, {} is used", manifest.id, manifest.dir,
                         duplicate->dir.string());
                continue;
            }

            Record record;
            if (const Record *existing = findRecord(manifest.id)) {
                record = *existing;
            } else {
                const auto stored = sStored.find(std::string_view(manifest.id));
                if (stored != sStored.end()) {
                    record.info.enabled = stored->second.enabled;
                    record.info.loadOrder = stored->second.loadOrder;
                } else {
                    record.info.enabled = true;
                    record.info.loadOrder = -1;
                }
                record.loaded = true;
                added.emplace_back(manifest.id);
            }
            fillInfo(record, manifest);
            next.push_back(std::move(record));
        }

        sRecords = std::move(next);
        for (Record &record: sRecords) {
            if (record.info.loadOrder < 0)
                record.info.loadOrder = nextLoadOrder();
        }
        normalize();
        scanRejected();
        return added;
    }

    void sortMods(std::vector<Record> &records) {
        if (records.size() <= 1)
            return;

        std::stable_sort(records.begin(), records.end(), [](const Record &a, const Record &b) {
            return a.info.loadOrder < b.info.loadOrder;
        });

        std::unordered_map<std::string_view, std::size_t> idToIndex;
        for (std::size_t i = 0; i < records.size(); ++i) {
            idToIndex.emplace(records[i].info.id, i);
        }

        const std::size_t n = records.size();
        std::vector<std::vector<std::size_t>> adj(n);
        std::vector<int> inDegree(n, 0);

        for (std::size_t i = 0; i < n; ++i) {
            for (const std::string &depId : records[i].info.dependencies) {
                const auto it = idToIndex.find(depId);
                if (it != idToIndex.end()) {
                    const std::size_t depIndex = it->second;
                    if (depIndex != i) {
                        adj[depIndex].push_back(i);
                        inDegree[i]++;
                    }
                }
            }
        }

        auto cmp = [](const std::pair<int, std::size_t> &a, const std::pair<int, std::size_t> &b) {
            return a.first > b.first;
        };
        std::priority_queue<std::pair<int, std::size_t>,
                            std::vector<std::pair<int, std::size_t>>,
                            decltype(cmp)> ready(cmp);

        for (std::size_t i = 0; i < n; ++i) {
            if (inDegree[i] == 0) {
                ready.emplace(records[i].info.loadOrder, i);
            }
        }

        std::vector<Record> sorted;
        sorted.reserve(n);

        while (!ready.empty()) {
            const auto [order, u] = ready.top();
            ready.pop();
            sorted.push_back(std::move(records[u]));

            for (std::size_t v : adj[u]) {
                if (--inDegree[v] == 0) {
                    ready.emplace(records[v].info.loadOrder, v);
                }
            }
        }

        if (sorted.size() < n) {
            LOG_WARN("Cyclic dependency detected");
            std::unordered_set<std::string_view> placed;
            for (const auto &r : sorted) {
                placed.insert(r.info.id);
            }
            for (auto &r : records) {
                if (r.info.id.empty() || !placed.contains(r.info.id)) {
                    sorted.push_back(std::move(r));
                }
            }
        }

        records = std::move(sorted);
    }

    std::vector<Record> snapshot() {
        return sRecords;
    }

    std::optional<Record> find(std::string_view id) {
        if (const Record *record = findRecord(id))
            return *record;
        return std::nullopt;
    }

    std::vector<Record> rejected() {
        return sRejected;
    }

    std::optional<Record> findRejected(std::string_view id) {
        const auto it = std::find_if(sRejected.begin(), sRejected.end(),
                                     [id](const Record &record) { return record.info.id == id; });
        if (it == sRejected.end())
            return std::nullopt;
        return *it;
    }

    int loadOrderOf(std::string_view id) {
        const Record *record = findRecord(id);
        return record ? record->info.loadOrder : static_cast<int>(sRecords.size());
    }

    std::vector<std::string> orderedIds() {
        std::vector<std::string> ids;
        ids.reserve(sRecords.size());
        for (const Record &record: sRecords)
            ids.push_back(record.info.id);
        return ids;
    }

    bool setEnabled(std::string_view id, bool enabled) {
        Record *record = findRecord(id);
        if (!record)
            return false;
        record->info.enabled = enabled;
        sStored[record->info.id].enabled = enabled;
        return true;
    }

    bool setLoaded(std::string_view id, bool loaded) {
        Record *record = findRecord(id);
        if (!record)
            return false;
        record->loaded = loaded;
        return true;
    }

    bool setNeedsRestart(std::string_view id, bool needsRestart) {
        Record *record = findRecord(id);
        if (!record)
            return false;
        record->info.needsRestart = needsRestart;
        return true;
    }

    void setLoadOrder(const std::vector<std::string> &orderedIds) {
        std::unordered_map<std::string_view, int> rank;
        for (const std::string &id: orderedIds)
            rank.emplace(id, static_cast<int>(rank.size()));

        const int unranked = static_cast<int>(rank.size());
        for (Record &record: sRecords) {
            const auto it = rank.find(record.info.id);
            record.info.loadOrder = it != rank.end() ? it->second : unranked + record.info.loadOrder;
        }
        normalize();
    }

    void forget(std::string_view id) {
        std::erase_if(sRecords, [id](const Record &record) { return record.info.id == id; });
        const auto stored = sStored.find(id);
        if (stored != sStored.end())
            sStored.erase(stored);
        normalize();
    }
}
