#include "cr/mod/host.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/events.hpp"
#include "cr/mod/running_mod.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <system_error>

namespace cr::mod {
    namespace fs = std::filesystem;

    namespace {
        fs::path absoluteOf(const fs::path &path) {
            std::error_code ec;
            fs::path absolute = fs::absolute(path, ec);
            return (ec ? path : absolute).lexically_normal();
        }

        bool overlaps(const fs::path &a, const fs::path &b) {
            const fs::path relative = a.lexically_relative(b);
            if (relative.empty())
                return false;
            const fs::path first = *relative.begin();
            return first != "..";
        }

        void ensureDirectory(const fs::path &path) {
            std::error_code ec;
            fs::create_directories(path, ec);
            if (ec)
                LOG_ERROR("could not create {}: {}", path.string(), ec.message());
        }
    }

    void Host::configure() {
        modsRoot_ = absoluteOf(Paths::UserDirFolder(Config::paths.mods_folder.value));
        dataRoot_ = absoluteOf(Paths::UserDirFolder("mod_data"));
        tempRoot_ = dataRoot_ / "tmp";
        storeRoot_ = dataRoot_ / "storage";
        extractRoot_ = tempRoot_ / "petrichor";

        if (overlaps(modsRoot_, dataRoot_) || overlaps(dataRoot_, modsRoot_))
            LOG_WARN("mods folder {} overlaps the mod data folder {}, mod discovery and uninstall may touch mod data",
                 modsRoot_.string(), dataRoot_.string());

        ensureDirectory(modsRoot_);
        ensureDirectory(dataRoot_);
        ensureDirectory(tempRoot_);
        ensureDirectory(storeRoot_);
        ensureDirectory(extractRoot_);

        modsDir_ = modsRoot_.string();
        tempDir_ = tempRoot_.string();
        storeDir_ = storeRoot_.string();
    }

    void Host::log(PetrichorLogLevel level, const char *tag, const char *msg) const {
        const char *source = tag ? tag : "petrichor";
        const char *text = msg ? msg : "";
        switch (level) {
            case PetrichorLogLevel::Error:
                LOG_ERROR("[{}] {}", source, text);
                break;
            case PetrichorLogLevel::Warn:
                LOG_WARN("[{}] {}", source, text);
                break;
            case PetrichorLogLevel::Debug:
                LOG_DEBUG("[{}] {}", source, text);
                break;
            case PetrichorLogLevel::Info:
            default:
                LOG_INFO("[{}] {}", source, text);
                break;
        }
    }

    const char *Host::mods_dir() const {
        return modsDir_.c_str();
    }

    const char *Host::temp_dir() const {
        return tempDir_.c_str();
    }

    const char *Host::store_dir() const {
        return storeDir_.c_str();
    }

    const char *Host::version() const {
        return APP_VERSION;
    }

    const char *Host::project_name() const {
        return GAME_TITLE;
    }

    void Host::mod_ctx_enter(const char *dir, const char *id) {
        const std::string_view modId = id ? id : "";
        if (!modId.empty()) {
            if (!enteredMods_.contains(modId))
                enteredMods_.emplace(modId);
            if (dir && dir[0]) {
                const auto it = modDirs_.find(modId);
                if (it == modDirs_.end())
                    modDirs_.emplace(std::string(modId), ModDir{dir, absoluteOf(fs::path(dir))});
                else if (it->second.raw != dir)
                    it->second = ModDir{dir, absoluteOf(fs::path(dir))};
            }
        }
        pushContext(modId);
        running::enter(modId);
        events::attach();
    }

    void Host::mod_ctx_exit() {
        running::leave();
        popContext();
    }

    fs::path Host::modDir(std::string_view id) const {
        const auto it = modDirs_.find(id);
        return it == modDirs_.end() ? fs::path() : it->second.path;
    }

    Host &host() {
        static Host instance;
        return instance;
    }
}
