#include "cr/mod/game_api.hpp"

#include "cr/mod/api/assets_override.hpp"
#include "cr/mod/api/res_redirect.hpp"
#include "cr/mod/context.hpp"
#include "cr/mod/host.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/mod/overrides.hpp"
#include "cr/mod/registry.hpp"

#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

namespace cr::mod {
namespace {

namespace fs = std::filesystem;

enum class PathError {
    None,
    NoMod,
    UnknownDir,
    Nul,
    Encoding,
    Absolute,
    Parent,
    Invalid,
};

fs::path modDirOf(std::string_view id) {
    if (id.empty()) return {};
    if (const auto record = registry::find(id); record && !record->dir.empty())
        return record->dir;
    return host().modDir(id);
}

std::string pathString(const fs::path &path) {
    const std::u8string generic = path.generic_u8string();
    return std::string(generic.begin(), generic.end());
}

void raise(lua_State *L, PathError error, const char *what, const char *text) {
    switch (error) {
        case PathError::None:
            break;
        case PathError::NoMod:
            luaL_error(L, "%s must be called while the mod loads or from its own callbacks (no active mod)", what);
            break;
        case PathError::UnknownDir:
            luaL_error(L, "%s: the folder of the active mod is unknown", what);
            break;
        case PathError::Nul:
            luaL_error(L, "%s: path must not contain NUL characters", what);
            break;
        case PathError::Encoding:
            luaL_error(L, "%s: path is not valid UTF-8", what);
            break;
        case PathError::Invalid:
            luaL_error(L, "%s: the path could not be resolved", what);
            break;
        case PathError::Absolute:
            luaL_error(L, "%s: '%s' must be a relative path", what, text);
            break;
        case PathError::Parent:
            luaL_error(L, "%s: '%s' must not contain '..'", what, text);
            break;
    }
}

bool validUtf8(std::string_view text) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t extra = 0;
        char32_t code = 0;
        if (lead < 0x80) {
            ++i;
            continue;
        }
        if (lead >= 0xC2 && lead <= 0xDF) {
            extra = 1;
            code = lead & 0x1F;
        } else if (lead >= 0xE0 && lead <= 0xEF) {
            extra = 2;
            code = lead & 0x0F;
        } else if (lead >= 0xF0 && lead <= 0xF4) {
            extra = 3;
            code = lead & 0x07;
        } else {
            return false;
        }
        if (text.size() - i <= extra) return false;
        for (std::size_t k = 1; k <= extra; ++k) {
            const auto next = static_cast<unsigned char>(text[i + k]);
            if ((next & 0xC0) != 0x80) return false;
            code = (code << 6) | (next & 0x3F);
        }
        if ((extra == 2 && code < 0x800) || (extra == 3 && (code < 0x10000 || code > 0x10FFFF)) ||
            (code >= 0xD800 && code <= 0xDFFF))
            return false;
        i += extra + 1;
    }
    return true;
}

PathError parseRelative(std::string_view text, fs::path &out) {
    if (text.find('\0') != std::string_view::npos) return PathError::Nul;
    if (!validUtf8(text)) return PathError::Encoding;
    std::string normalized(text);
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    fs::path relative(std::u8string(normalized.begin(), normalized.end()));
    if (relative.has_root_name() || relative.has_root_directory() || (!normalized.empty() && normalized.front() == '/'))
        return PathError::Absolute;
    for (const fs::path &part: relative) {
        if (part == "..") return PathError::Parent;
    }
    out = std::move(relative);
    return PathError::None;
}

PathError modDirPath(const fs::path &relative, bool assets, std::string &out) {
    const std::string &id = activeModId();
    if (id.empty()) return PathError::NoMod;
    const fs::path dir = modDirOf(id);
    if (dir.empty()) return PathError::UnknownDir;
    if (!assets)
        out = pathString(dir.lexically_normal());
    else if (relative.empty())
        out = pathString((dir / "assets").lexically_normal());
    else
        out = pathString((dir / "assets" / relative).lexically_normal());
    return PathError::None;
}

PathError resolve(std::string_view text, bool assets, std::string &out) {
    try {
        fs::path relative;
        if (assets) {
            if (const PathError error = parseRelative(text, relative); error != PathError::None)
                return error;
        }
        return modDirPath(relative, assets, out);
    } catch (const std::exception &) {
        return PathError::Invalid;
    }
}

int pushResolved(lua_State *L, std::string_view text, bool assets, const char *what, const char *shown) {
    std::string path;
    const PathError error = resolve(text, assets, path);
    if (error != PathError::None) raise(L, error, what, shown);
    lua_pushlstring(L, path.data(), path.size());
    return 1;
}

int assetsRead(lua_State *L) {
    const char *path = luaL_checkstring(L, 1);
    const overrides::Bytes bytes = overrides::read(path);
    if (!bytes) {
        lua_pushnil(L);
        return 1;
    }
    lua_pushlstring(L, reinterpret_cast<const char *>(bytes->data()), bytes->size());
    return 1;
}

int assetsPath(lua_State *L) {
    std::size_t length = 0;
    const char *text = luaL_checklstring(L, 1, &length);
    const std::string_view view(text, length);
    return pushResolved(L, view, true, "Assets.path", validUtf8(view) ? text : "<invalid UTF-8>");
}

int assetsModPath(lua_State *L) {
    return pushResolved(L, {}, false, "Assets.mod_path", "");
}

int assetsSetOverride(lua_State *L) {
    const char *virtualPath = luaL_checkstring(L, 1);
    const char *realPath = luaL_checkstring(L, 2);
    lua_pushboolean(L, api::AssetsOverrideManager::instance().setOverride(virtualPath, realPath));
    return 1;
}

int assetsClearOverride(lua_State *L) {
    const char *virtualPath = luaL_checkstring(L, 1);
    lua_pushboolean(L, api::AssetsOverrideManager::instance().clearOverride(virtualPath));
    return 1;
}

int assetsSetResRedirect(lua_State *L) {
    const char *dstArc = luaL_checkstring(L, 1);
    int dstIndex = static_cast<int>(luaL_checkinteger(L, 2));
    const char *srcArc = luaL_checkstring(L, 3);
    int srcIndex = static_cast<int>(luaL_checkinteger(L, 4));
    lua_pushboolean(L, api::ResRedirectManager::instance().set(dstArc, dstIndex, srcArc, srcIndex));
    return 1;
}

int assetsClearResRedirect(lua_State *L) {
    const char *dstArc = luaL_checkstring(L, 1);
    int dstIndex = static_cast<int>(luaL_checkinteger(L, 2));
    lua_pushboolean(L, api::ResRedirectManager::instance().clear(dstArc, dstIndex));
    return 1;
}

int assetsResRedirectReady(lua_State *L) {
    const char *dstArc = luaL_checkstring(L, 1);
    int dstIndex = static_cast<int>(luaL_checkinteger(L, 2));
    lua_pushboolean(L, api::ResRedirectManager::instance().ready(dstArc, dstIndex));
    return 1;
}

int assetsCall(lua_State *L) {
    lua_remove(L, 1);
    std::string_view modId = activeModId();
    if (modId.empty()) luaL_error(L, "assets() called outside mod load context");
    const char *rel = luaL_checkstring(L, 1);
    std::string path;
    if (modId.empty()) {
        path = rel;
    } else if (!rel || !rel[0]) {
        path = std::string(modId);
    } else {
        path = std::string(modId) + "/" + rel;
    }
    lua_pushlstring(L, path.data(), path.size());
    return 1;
}

} // namespace

int openCourageAssets(lua_State *L) {
    lua_createtable(L, 0, 8);
    lua::setFunction(L, "read", assetsRead);
    lua::setFunction(L, "path", assetsPath);
    lua::setFunction(L, "mod_path", assetsModPath);
    lua::setFunction(L, "set_override", assetsSetOverride);
    lua::setFunction(L, "clear_override", assetsClearOverride);
    lua::setFunction(L, "set_res_redirect", assetsSetResRedirect);
    lua::setFunction(L, "clear_res_redirect", assetsClearResRedirect);
    lua::setFunction(L, "res_redirect_ready", assetsResRedirectReady);

    lua_createtable(L, 0, 1);
    lua_pushcfunction(L, assetsCall, "__call");
    lua_setfield(L, -2, "__call");
    lua_setmetatable(L, -2);

    return 1;
}

} // namespace cr::mod
