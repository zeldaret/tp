#ifndef CR_MODBROWSER_RECORDS_HPP
#define CR_MODBROWSER_RECORDS_HPP

#include <optional>
#include <string>
#include <vector>

namespace cr::modbrowser {
    struct InstallRecord {
        std::string id;
        std::string slug;
        std::string version;
        std::string file;
        bool manual = false;
    };

    std::vector<InstallRecord> installRecords();

    std::optional<InstallRecord> findRecord(const std::string &id);

    void saveRecord(const InstallRecord &record);

    void forgetRecord(const std::string &id);
}

#endif
