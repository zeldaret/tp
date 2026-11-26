#ifndef CR_MOD_HOST_HPP
#define CR_MOD_HOST_HPP

#include <petrichor/petrichor.h>

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>

namespace cr::mod {
    class Host final : public IPetrichorHost {
    public:
        void configure();

        void log(PetrichorLogLevel level, const char *tag, const char *msg) const override;

        const char *mods_dir() const override;

        const char *temp_dir() const override;

        const char *store_dir() const override;

        const char *version() const override;

        const char *project_name() const override;

        void mod_ctx_enter(const char *dir, const char *id) override;

        void mod_ctx_exit() override;

        const std::filesystem::path &modsRoot() const { return modsRoot_; }
        const std::filesystem::path &dataRoot() const { return dataRoot_; }
        const std::filesystem::path &tempRoot() const { return tempRoot_; }
        const std::filesystem::path &storeRoot() const { return storeRoot_; }
        const std::filesystem::path &extractRoot() const { return extractRoot_; }
        const std::set<std::string, std::less<> > &enteredMods() const { return enteredMods_; }

        std::filesystem::path modDir(std::string_view id) const;

    private:
        struct ModDir {
            std::string raw;
            std::filesystem::path path;
        };

        std::filesystem::path modsRoot_;
        std::filesystem::path dataRoot_;
        std::filesystem::path tempRoot_;
        std::filesystem::path storeRoot_;
        std::filesystem::path extractRoot_;
        std::string modsDir_;
        std::string tempDir_;
        std::string storeDir_;
        std::set<std::string, std::less<> > enteredMods_;
        std::map<std::string, ModDir, std::less<> > modDirs_;
    };

    Host &host();
}

#endif
