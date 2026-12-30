#ifndef CR_MOD_REGISTRY_HPP
#define CR_MOD_REGISTRY_HPP

#include "cr/mod/runtime.hpp"

#include <petrichor/petrichor.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace cr::mod::registry {
    struct Record {
        ModInfo info;
        std::filesystem::path source;
        std::filesystem::path dir;
        bool archive = false;
        bool sourceAmbiguous = false;
        bool loaded = false;
    };

    void loadState();

    bool saveState();

    bool storeDisabled(std::string_view id);

    std::vector<std::string> refresh(const std::vector<PetrichorManifest> &manifests);

    void sortMods(std::vector<Record> &records);

    std::vector<Record> snapshot();

    std::optional<Record> find(std::string_view id);

    std::vector<Record> rejected();

    std::optional<Record> findRejected(std::string_view id);

    int loadOrderOf(std::string_view id);

    std::vector<std::string> orderedIds();

    bool setEnabled(std::string_view id, bool enabled);

    bool setLoaded(std::string_view id, bool loaded);

    bool setNeedsRestart(std::string_view id, bool needsRestart);

    void setLoadOrder(const std::vector<std::string> &orderedIds);

    void forget(std::string_view id);

    void detach(std::string_view id);
}

#endif
