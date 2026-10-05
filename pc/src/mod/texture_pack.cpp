#include "cr/mod/texture_pack.hpp"
#include "cr/core/paths.hpp"
#include <rainfall/render/texture/texture_pack.h>
#include <filesystem>

namespace fs = std::filesystem;

namespace cr::texpack {

static bool s_initialized = false;

void init() {
    if (s_initialized) {
        return;
    }

    fs::path userDir = Paths::GetUserDir();
    fs::path packDir = userDir / "texturepacks";
    fs::path dumpDir = userDir / "dump";

    Paths::EnsureDirectory(packDir);
    Paths::EnsureDirectory(dumpDir);

    rfTexPackInitCustom(packDir.string().c_str(), dumpDir.string().c_str());
    s_initialized = true;
}

void shutdown() {
    if (!s_initialized) {
        return;
    }

    rfTexPackShutdown();
    s_initialized = false;
}

void rescan() {
    if (!s_initialized) {
        return;
    }

    rfTexPackRescan();
}

bool isEnabled() {
    return rfTexPackIsEnabled() != 0;
}

void setEnabled(bool enabled) {
    rfTexPackSetEnabled(enabled ? 1 : 0);
}

unsigned int getPackCount() {
    return rfTexPackGetPackCount();
}

unsigned int getTextureCount() {
    return rfTexPackGetTextureCount();
}

const char* getPackName(unsigned int index) {
    return rfTexPackGetPackName(index);
}

const char* getRootDir() {
    return rfTexPackGetRootDir();
}

} // namespace cr::texpack
