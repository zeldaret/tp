#include "cr/mod/events.hpp"

#include "cr/mod/context.hpp"
#include "cr/mod/lua_util.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "SSystem/SComponent/c_phase.h"
#include "d/d_com_inf_game.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"

#include <lua.h>
#include <lualib.h>
#include <petrichor/luau.h>
#include <petrichor/petrichor.h>

#include "prelude_courage_events_inc.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <mutex>
#include <string>

namespace cr::mod::events {
    namespace {
        lua_State *sAttachedState = nullptr;
        bool sAttached = false;
        int sFireRef = LUA_NOREF;
        int sReleaseRef = LUA_NOREF;

        bool sSceneLoaded = false;
        fpc_ProcID sSceneId = 0;
        fpc_ProcID sLastLoadedId = 0;
        bool sHasLastLoaded = false;
        std::string sSceneStage;
        int sStayRoom = -1;
        bool sNextStageEnabled = false;

        int nativeActiveModId(lua_State *L) {
            const std::string &id = activeModId();
            lua_pushlstring(L, id.data(), id.size());
            return 1;
        }

        int nativeCallAs(lua_State *L) {
            std::size_t ownerLength = 0;
            const char *owner = luaL_optlstring(L, 1, "", &ownerLength);
            luaL_checktype(L, 2, LUA_TFUNCTION);
            const char *event = luaL_optstring(L, 4, "?");

            const std::string ownerId(owner, ownerLength);
            const std::string what = std::string("event '") + event + "' listener";
            ModScope scope(ownerId);
            lua_pushvalue(L, 2);
            lua_pushvalue(L, 3);
            lua_pushboolean(L, lua::protectedCall(L, 1, 0, ownerId, what));
            return 1;
        }

        void pushPayload(lua_State *L, const Payload &payload) {
            lua_createtable(L, 0, static_cast<int>(payload.size()));
            for (const Field &field: payload) {
                if (const auto *number = std::get_if<double>(&field.value))
                    lua_pushnumber(L, *number);
                else if (const auto *flag = std::get_if<bool>(&field.value))
                    lua_pushboolean(L, *flag);
                else {
                    const std::string &text = std::get<std::string>(field.value);
                    lua_pushlstring(L, text.data(), text.size());
                }
                lua_setfield(L, -2, field.key.c_str());
            }
        }

        void appendJsonString(std::string &out, std::string_view text) {
            out.push_back('"');
            for (const char c: text) {
                switch (c) {
                    case '"':
                        out += "\\\"";
                        break;
                    case '\\':
                        out += "\\\\";
                        break;
                    case '\n':
                        out += "\\n";
                        break;
                    case '\r':
                        out += "\\r";
                        break;
                    case '\t':
                        out += "\\t";
                        break;
                    default:
                        if (static_cast<unsigned char>(c) < 0x20) {
                            char buffer[8];
                            std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned>(c));
                            out += buffer;
                        } else {
                            out.push_back(c);
                        }
                        break;
                }
            }
            out.push_back('"');
        }

        std::string payloadJson(const Payload &payload) {
            std::string out = "{";
            bool first = true;
            for (const Field &field: payload) {
                if (!first)
                    out.push_back(',');
                first = false;
                appendJsonString(out, field.key);
                out.push_back(':');
                if (const auto *number = std::get_if<double>(&field.value)) {
                    char buffer[64];
                    std::snprintf(buffer, sizeof(buffer), "%.17g", *number);
                    out += buffer;
                } else if (const auto *flag = std::get_if<bool>(&field.value)) {
                    out += *flag ? "true" : "false";
                } else {
                    appendJsonString(out, std::get<std::string>(field.value));
                }
            }
            out.push_back('}');
            return out;
        }

        void fireFallback(std::string_view name, const Payload *payload) {
            if (!petrichor::lua_state())
                return;
            try {
                const std::string event(name);
                const std::string json = payload ? payloadJson(*payload) : std::string();
                petrichor::luau_fire_event(event.c_str(), json.empty() ? nullptr : json.c_str());
            } catch (const std::exception &e) {
                LOG_ERROR("firing event '{}' failed: {}", name, e.what());
            }
        }

        struct FireCall {
            std::string_view name;
            const Payload *payload = nullptr;
        };

        int fireTrampoline(lua_State *T) {
            const auto *call = static_cast<const FireCall *>(lua_touserdata(T, 1));
            const std::string what = "firing event '" + std::string(call->name) + "'";
            lua_rawgeti(T, LUA_REGISTRYINDEX, sFireRef);
            lua_pushlstring(T, call->name.data(), call->name.size());
            if (call->payload)
                pushPayload(T, *call->payload);
            else
                lua_pushnil(T);
            lua::protectedCall(T, 2, 0, "", what);
            return 0;
        }

        int releaseTrampoline(lua_State *T) {
            const auto *modId = static_cast<const std::string_view *>(lua_touserdata(T, 1));
            lua_rawgeti(T, LUA_REGISTRYINDEX, sReleaseRef);
            lua_pushlstring(T, modId->data(), modId->size());
            lua::protectedCall(T, 1, 0, *modId, "releasing event listeners");
            return 0;
        }

        int takeRef(lua_State *T, int tableIndex, const char *field) {
            lua_getfield(T, tableIndex, field);
            if (!lua_isfunction(T, -1)) {
                lua_pop(T, 1);
                return LUA_NOREF;
            }
            const int ref = lua_ref(T, -1);
            lua_pop(T, 1);
            return ref;
        }

        bool installBridge(lua_State *T) {
            lua_getfield(T, LUA_REGISTRYINDEX, "_petrichor_modcache");
            if (!lua_istable(T, -1)) {
                LOG_WARN("Petrichor module cache is missing, events use the built-in dispatcher");
                return false;
            }
            lua_getfield(T, -1, "Petrichor.Events");
            if (!lua_istable(T, -1)) {
                LOG_WARN("Petrichor.Events is not loaded, events use the built-in dispatcher");
                return false;
            }
            if (lua_getreadonly(T, -1)) {
                LOG_WARN("Petrichor.Events is read-only, events use the built-in dispatcher");
                return false;
            }
            const int eventsIndex = lua_gettop(T);

            if (!petrichor::luau_load_module(T, "Courage.Events", courage_events_luau, courage_events_luau_len) ||
                !lua_isfunction(T, -1)) {
                LOG_WARN("could not load the event bridge, events use the built-in dispatcher");
                return false;
            }

            lua_pushvalue(T, eventsIndex);
            lua_createtable(T, 0, 2);
            lua::setFunction(T, "activeModId", nativeActiveModId);
            lua::setFunction(T, "callAs", nativeCallAs);
            if (!lua::protectedCall(T, 2, 1, "", "event bridge setup") || !lua_istable(T, -1)) {
                LOG_WARN("event bridge setup failed, events use the built-in dispatcher");
                return false;
            }

            const int bridgeIndex = lua_gettop(T);
            sFireRef = takeRef(T, bridgeIndex, "fire");
            sReleaseRef = takeRef(T, bridgeIndex, "release");
            return sFireRef != LUA_NOREF && sReleaseRef != LUA_NOREF;
        }

        int installTrampoline(lua_State *T) {
            auto *installed = static_cast<bool *>(lua_touserdata(T, 1));
            *installed = installBridge(T);
            return 0;
        }

        void fireSceneLoad(base_process_class *scene) {
            sSceneLoaded = true;
            sSceneId = scene->id;
            sLastLoadedId = scene->id;
            sHasLastLoaded = true;
            const char *stage = dComIfGp_getStartStageName();
            sSceneStage = stage ? stage : "";
            sStayRoom = dComIfGp_roomControl_getStayNo();

            const Payload payload = {
                {"stage", sSceneStage},
                {"room", static_cast<double>(dComIfGp_getStartStageRoomNo())},
                {"point", static_cast<double>(dComIfGp_getStartStagePoint())},
                {"layer", static_cast<double>(dComIfG_play_c::getLayerNo(0))},
            };
            fire("scene_load", &payload);
        }

        void fireSceneUnload() {
            sSceneLoaded = false;
            const Payload payload = {{"stage", sSceneStage}};
            sStayRoom = -1;
            fire("scene_unload", &payload);
        }

        void pollScene() {
            base_process_class *scene = fpcM_SearchByName(static_cast<s16>(fpcNm_PLAY_SCENE_e));

            if (sSceneLoaded && (!scene || scene->id != sSceneId))
                fireSceneUnload();

            if (!sSceneLoaded && scene && scene->state.create_phase == cPhs_NEXT_e &&
                (!sHasLastLoaded || scene->id != sLastLoadedId))
                fireSceneLoad(scene);
        }

        void pollNextStage() {
            const bool enabled = dComIfGp_isEnableNextStage() != 0;
            if (enabled && !sNextStageEnabled) {
                const char *stage = dComIfGp_getNextStageName();
                const Payload payload = {
                    {"stage", std::string(stage ? stage : "")},
                    {"point", static_cast<double>(dComIfGp_getNextStagePoint())},
                    {"room", static_cast<double>(dComIfGp_getNextStageRoomNo())},
                    {"layer", static_cast<double>(dComIfGp_getNextStageLayer())},
                };
                sNextStageEnabled = true;
                fire("scene_change", &payload);
                return;
            }
            sNextStageEnabled = enabled;
        }

        void pollRoom() {
            if (!sSceneLoaded)
                return;
            const int stay = dComIfGp_roomControl_getStayNo();
            if (stay < 0 || stay == sStayRoom)
                return;
            const int previous = sStayRoom;
            sStayRoom = stay;
            if (previous < 0)
                return;
            const Payload payload = {
                {"room", static_cast<double>(stay)},
                {"previous", static_cast<double>(previous)},
            };
            fire("room_change", &payload);
        }
    }

    void attach() {
        lua_State *main = petrichor::lua_state();
        if (!main || sAttachedState == main)
            return;

        sAttachedState = main;
        sAttached = false;
        sFireRef = LUA_NOREF;
        sReleaseRef = LUA_NOREF;

        lua_State *T = lua::callbackThread();
        if (!T)
            return;
        bool installed = false;
        lua::runProtected(T, &installTrampoline, &installed, "", "event bridge setup");
        if (!installed) {
            sFireRef = LUA_NOREF;
            sReleaseRef = LUA_NOREF;
        }
        sAttached = installed;
    }

    void fire(std::string_view name, const Payload *payload) {
        if (!sAttached || sAttachedState != petrichor::lua_state()) {
            fireFallback(name, payload);
            return;
        }

        lua_State *T = lua::callbackThread();
        if (!T)
            return;
        FireCall call{name, payload};
        lua::runProtected(T, &fireTrampoline, &call, "", "event dispatch");
    }

    void firePreFrame(float dt) {
        const Payload payload = {{"dt", static_cast<double>(dt)}};
        fire("pre_frame", &payload);
    }

    void firePostFrame() {
        fire("post_frame", nullptr);
    }

    void pollGameState() {
        pollScene();
        pollNextStage();
        pollRoom();
    }

    bool sceneLoaded() {
        return sSceneLoaded;
    }

    void releaseMod(std::string_view modId) {
        if (!sAttached || sAttachedState != petrichor::lua_state() || sReleaseRef == LUA_NOREF)
            return;
        lua_State *T = lua::callbackThread();
        if (!T)
            return;
        lua::runProtected(T, &releaseTrampoline, &modId, modId, "releasing event listeners");
    }

    void reset() {
        sAttachedState = nullptr;
        sAttached = false;
        sFireRef = LUA_NOREF;
        sReleaseRef = LUA_NOREF;
        sSceneLoaded = false;
        sSceneId = 0;
        sLastLoadedId = 0;
        sHasLastLoaded = false;
        sSceneStage.clear();
        sStayRoom = -1;
        sNextStageEnabled = false;
        std::lock_guard<std::mutex> lock(sQueueMutex);
        sSettingQueue.clear();
    }
}
