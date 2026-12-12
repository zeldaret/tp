#include "cr/modbrowser/records.hpp"
#include "cr/mod/host.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <mutex>

namespace cr::modbrowser {
    namespace {
        namespace fs = std::filesystem;
        using Json = nlohmann::json;

        std::mutex recordsMutex;

        fs::path recordsFile() {
            return mod::host().dataRoot() / "modbrowser.json";
        }

        std::vector<InstallRecord> readRecords() {
            std::vector<InstallRecord> records;
            std::ifstream in(recordsFile());
            if (!in)
                return records;

            const Json document = Json::parse(in, nullptr, false);
            const auto installs = document.is_object() ? document.find("installs") : document.end();
            if (!document.is_object() || installs == document.end() || !installs->is_array())
                return records;

            for (const Json &item: *installs) {
                if (item.is_object())
                    records.push_back({item.value("id", ""), item.value("slug", ""), item.value("version", ""), item.value("file", ""), item.value("manual", false)});
            }
            return records;
        }

        void writeRecords(const std::vector<InstallRecord> &records) {
            Json installs = Json::array();
            for (const InstallRecord &record: records)
                installs.push_back({{"id", record.id}, {"slug", record.slug}, {"version", record.version}, {"file", record.file}, {"manual", record.manual}});

            std::ofstream out(recordsFile(), std::ios::trunc);
            out << Json{{"installs", installs}}.dump(2);
            if (!out)
                LOG_WARN("could not save {}", recordsFile().string());
        }
    }

    std::vector<InstallRecord> installRecords() {
        std::lock_guard lock(recordsMutex);
        return readRecords();
    }

    std::optional<InstallRecord> findRecord(const std::string &id) {
        std::lock_guard lock(recordsMutex);
        const std::vector<InstallRecord> records = readRecords();
        const auto found = std::find_if(records.begin(), records.end(), [&id](const InstallRecord &record) { return record.id == id; });
        return found == records.end() ? std::nullopt : std::optional(*found);
    }

    void saveRecord(const InstallRecord &record) {
        std::lock_guard lock(recordsMutex);
        std::vector<InstallRecord> records = readRecords();
        std::erase_if(records, [&record](const InstallRecord &existing) { return existing.id == record.id; });
        records.push_back(record);
        writeRecords(records);
    }

    void forgetRecord(const std::string &id) {
        std::lock_guard lock(recordsMutex);
        std::vector<InstallRecord> records = readRecords();
        std::erase_if(records, [&id](const InstallRecord &record) { return record.id == id; });
        writeRecords(records);
    }
}
