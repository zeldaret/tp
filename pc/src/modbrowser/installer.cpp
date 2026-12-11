#include "cr/modbrowser/installer.hpp"
#include "cr/core/version.hpp"
#include "cr/mod/host.hpp"
#include "cr/modbrowser/archive.hpp"
#include "cr/modbrowser/records.hpp"
#include "cr/net/sha256.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <petrichor/petrichor_version.hpp>

#include <algorithm>
#include <cctype>
#include <string_view>

namespace cr::modbrowser {
    namespace {
        namespace fs = std::filesystem;

        constexpr std::uint64_t maxArchiveBytes = 512ull << 20;
        constexpr std::size_t maxNameLength = 128;

        bool isSafeName(std::string_view name) {
            if (name.empty() || name.size() > maxNameLength || name.front() == '.')
                return false;
            return std::all_of(name.begin(), name.end(), [](unsigned char character) {
                return std::isalnum(character) || character == '.' || character == '_' || character == '-';
            });
        }

        std::string fileSafe(std::string text) {
            std::replace_if(text.begin(), text.end(), [](unsigned char character) {
                return !std::isalnum(character) && character != '.' && character != '_' && character != '-';
            }, '_');
            return text.empty() ? "0" : text;
        }

        std::string lowerAscii(std::string text) {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            return text;
        }

        bool isNewerThan(const std::string &required, const std::string &running) {
            const version::Version requiredVersion = version::parse(required);
            const version::Version runningVersion = version::parse(running);
            return version::isValid(requiredVersion) && version::isValid(runningVersion) && requiredVersion > runningVersion;
        }

        bool hasLocalMod(const std::vector<LocalMod> &localMods, const std::string &id) {
            return std::any_of(localMods.begin(), localMods.end(), [&id](const LocalMod &local) { return local.id == id; });
        }

        std::string joined(const std::vector<std::string> &items) {
            std::string text;
            for (const std::string &item: items)
                text += (text.empty() ? "" : ", ") + item;
            return text;
        }

        std::string compatibilityProblem(const Manifest &manifest, const std::vector<LocalMod> &localMods) {
            if (!manifest.engineVersion.empty() && isNewerThan(manifest.engineVersion, PETRICHOR_VERSION_STRING))
                return "this mod needs Petrichor " + manifest.engineVersion + ", the game has " + PETRICHOR_VERSION_STRING;
            if (!manifest.hostVersion.empty() && isNewerThan(manifest.hostVersion, APP_VERSION))
                return "this mod needs Courage Reborn " + manifest.hostVersion + " or newer, you have " + APP_VERSION;

            std::vector<std::string> missing;
            for (const std::string &dependency: manifest.dependencies) {
                if (!hasLocalMod(localMods, dependency))
                    missing.push_back(dependency);
            }
            if (!missing.empty())
                return "install these mods first: " + joined(missing);

            std::vector<std::string> clashes;
            for (const std::string &conflict: manifest.conflicts) {
                if (conflict != manifest.id && hasLocalMod(localMods, conflict))
                    clashes.push_back(conflict);
            }
            if (!clashes.empty())
                return "this mod conflicts with installed mods: " + joined(clashes);
            return {};
        }

        bool moveIntoPlace(const fs::path &source, const fs::path &target, std::string &error) {
            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            fs::path partial = target;
            partial += ".partial";

            fs::rename(source, partial, ec);
            if (ec) {
                ec.clear();
                fs::copy_file(source, partial, fs::copy_options::overwrite_existing, ec);
            }
            if (!ec)
                fs::rename(partial, target, ec);
            if (ec) {
                fs::remove(partial, ec);
                error = "could not move the mod into the mods folder";
                return false;
            }
            return true;
        }

        bool verifyDownload(const InstallJob &job, const fs::path &download, std::string &error) {
            std::error_code ec;
            if (job.size > 0 && fs::file_size(download, ec) != job.size) {
                error = "the download size does not match the mod site";
                return false;
            }
            if (job.sha256.empty())
                return true;

            const std::string digest = net::sha256File(download);
            if (digest.empty()) {
                error = "this build cannot check the download's checksum";
                return false;
            }
            if (digest != lowerAscii(job.sha256)) {
                error = "the download is damaged, its checksum does not match";
                return false;
            }
            return true;
        }

        bool placeMod(const InstallJob &job, const Manifest &manifest, const std::vector<LocalMod> &localMods, const fs::path &download, InstallResult &result) {
            if (!isSafeName(manifest.id)) {
                result.error = "the mod id " + manifest.id + " cannot be used as a file name";
                return false;
            }

            const auto local = std::find_if(localMods.begin(), localMods.end(), [&manifest](const LocalMod &mod) { return mod.id == manifest.id; });
            const std::optional<InstallRecord> record = findRecord(manifest.id);
            result.id = manifest.id;
            result.name = manifest.name.empty() ? manifest.id : manifest.name;
            if (local != localMods.end() && (!record || record->manual)) {
                saveRecord({manifest.id, job.slug, local->version, {}, true});
                result.version = local->version;
                result.manual = true;
                return true;
            }
            if (local != localMods.end() && local->version == manifest.version) {
                result.error = manifest.id + " " + manifest.version + " is already installed";
                return false;
            }

            result.error = compatibilityProblem(manifest, localMods);
            if (!result.error.empty())
                return false;

            const std::string fileName = manifest.id + "-" + fileSafe(manifest.version) + ".crm";
            const fs::path target = mod::host().modsRoot() / fileName;
            std::error_code ec;
            if (fs::exists(target, ec)) {
                result.error = fileName + " is already in the mods folder";
                return false;
            }

            result.version = manifest.version;
            result.fileName = fileName;
            if (local != localMods.end()) {
                result.replacedId = manifest.id;
                result.stagedFile = download.parent_path() / fileName;
                fs::rename(download, result.stagedFile, ec);
                if (ec) {
                    result.error = "could not stage the update";
                    return false;
                }
            } else if (!moveIntoPlace(download, target, result.error)) {
                return false;
            }

            saveRecord({manifest.id, job.slug, manifest.version, fileName, false});
            return true;
        }
    }

    InstallResult installArchive(const InstallJob &job, const std::vector<LocalMod> &localMods, const net::Progress &progress) {
        InstallResult result;
        if (job.size > maxArchiveBytes) {
            result.error = "this mod is larger than the download limit";
            return result;
        }

        std::error_code ec;
        const fs::path folder = mod::host().tempRoot() / "downloads";
        fs::create_directories(folder, ec);
        const fs::path download = folder / ((isSafeName(job.slug) ? job.slug : std::string("link")) + ".download");

        const std::uint64_t limit = job.size > 0 ? job.size : maxArchiveBytes;
        bool tooLarge = false;
        const auto guarded = [&](std::uint64_t received, std::uint64_t total) {
            tooLarge = received > limit || total > limit;
            return !tooLarge && (!progress || progress(received, total != 0 ? total : job.size));
        };

        Manifest manifest;
        const bool installed = net::download(job.url, download, guarded, result.error) && verifyDownload(job, download, result.error) &&
                               inspectArchive(download, manifest, result.error) && placeMod(job, manifest, localMods, download, result);
        if (tooLarge)
            result.error = "the download is larger than the mod site said";

        fs::remove(download, ec);
        if (!installed)
            result.stagedFile.clear();
        if (installed)
            LOG_INFO("installed mod {} {}", result.id, result.version);
        else
            LOG_WARN("mod install from {} failed: {}", job.url, result.error);
        return result;
    }
}
