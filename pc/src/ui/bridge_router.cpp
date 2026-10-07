#include "cr/ui/bridge_router.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/core/config/qol_presets.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/settings/settings.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/saves.hpp"
#include "cr/ui/session.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "d/d_com_inf_game.h"
#include "f_pc/f_pc_manager.h"
#include "f_pc/f_pc_name.h"
#include "m_Do/m_Do_Reset.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <rainfall/input/gamepad.h>
#include <rainfall/render/texture/texture_pack.h>

#include <SDL3/SDL.h>

#include <cctype>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

namespace cr::ui {
    namespace {
        using JsonWriter = rapidjson::Writer<rapidjson::StringBuffer>;

        const char *schemaKind(settings::Kind kind) {
            switch (kind) {
                case settings::Kind::Bool:
                    return "toggle";
                case settings::Kind::Int:
                    return "int_slider";
                case settings::Kind::Float:
                    return "float_slider";
                case settings::Kind::String:
                    return "text";
            }
            return "text";
        }

        template<typename Fill>
        std::string buildJson(Fill &&fill) {
            rapidjson::StringBuffer buffer;
            JsonWriter writer(buffer);
            fill(writer);
            return buffer.GetString();
        }

        void writeString(JsonWriter &writer, std::string_view value) {
            writer.String(value.data(), static_cast<rapidjson::SizeType>(value.size()));
        }

        void writeKey(JsonWriter &writer, std::string_view key) {
            writer.Key(key.data(), static_cast<rapidjson::SizeType>(key.size()));
        }

        void writeFloat(JsonWriter &writer, float value) {
            char buffer[32];
            const auto [end, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (ec != std::errc()) {
                writer.Double(value);
                return;
            }
            writer.RawValue(buffer, static_cast<size_t>(end - buffer), rapidjson::kNumberType);
        }

        void writeValue(JsonWriter &writer, const settings::Value &value) {
            std::visit(
                [&](const auto &v) {
                    using V = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<V, bool>) {
                        writer.Bool(v);
                    } else if constexpr (std::is_same_v<V, int>) {
                        writer.Int(v);
                    } else if constexpr (std::is_same_v<V, float>) {
                        writeFloat(writer, v);
                    } else {
                        writeString(writer, v);
                    }
                },
                value);
        }

        std::string schemaJson() {
            return buildJson([](JsonWriter &writer) {
                writer.StartArray();
                for (const settings::Entry &entry: settings::entries()) {
                    writer.StartObject();
                    writer.Key("id");
                    writeString(writer, entry.id);
                    writer.Key("category");
                    writeString(writer, entry.category);
                    writer.Key("label");
                    writeString(writer, entry.id);
                    writer.Key("kind");
                    writer.String(schemaKind(entry.kind));
                    if (entry.bounded) {
                        writer.Key("min");
                        writeFloat(writer, entry.minValue);
                        writer.Key("max");
                        writeFloat(writer, entry.maxValue);
                    }
                    writer.EndObject();
                }
                writer.EndArray();
            });
        }

        std::string valuesJson() {
            return buildJson([](JsonWriter &writer) {
                writer.StartObject();
                for (const settings::Entry &entry: settings::entries()) {
                    writeKey(writer, entry.id);
                    writeValue(writer, settings::get(entry));
                }
                writer.EndObject();
            });
        }

        std::string changedEventJson(const settings::Entry &entry) {
            return buildJson([&entry](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("type");
                writer.String("settings/changed");
                writer.Key("id");
                writeString(writer, entry.id);
                writer.Key("value");
                writeValue(writer, settings::get(entry));
                writer.EndObject();
            });
        }

        std::optional<settings::Value> valueFromJson(const rapidjson::Value &json) {
            if (json.IsBool())
                return json.GetBool();
            if (json.IsInt())
                return json.GetInt();
            if (json.IsNumber())
                return static_cast<float>(json.GetDouble());
            if (json.IsString())
                return std::string(json.GetString(), json.GetStringLength());
            return std::nullopt;
        }

        std::string_view stringMember(const rapidjson::Value &object, const char *name) {
            const auto it = object.FindMember(name);
            if (it == object.MemberEnd() || !it->value.IsString())
                return {};
            return {it->value.GetString(), it->value.GetStringLength()};
        }

        int intMember(const rapidjson::Value &object, const char *name, int fallback) {
            const auto it = object.FindMember(name);
            if (it == object.MemberEnd() || !it->value.IsInt())
                return fallback;
            return it->value.GetInt();
        }

        void handleSettingsSet(const rapidjson::Document &doc) {
            const auto id = doc.FindMember("id");
            const auto value = doc.FindMember("value");
            if (id == doc.MemberEnd() || !id->value.IsString() || value == doc.MemberEnd())
                return;

            const std::string_view key(id->value.GetString(), id->value.GetStringLength());
            const settings::Entry *entry = settings::find(key);
            if (!entry) {
                LOG_WARN("settings/set: unknown id {}", key);
                return;
            }

            const std::optional<settings::Value> parsed = valueFromJson(value->value);
            if (!parsed) {
                LOG_WARN("settings/set: unsupported value type for {}", key);
                return;
            }

            settings::set(*entry, *parsed);
        }

        void startGame() {
            if (phase() != Phase::Boot)
                return;
            enterGame();
            overlay().closeMenu();
        }

        void returnToTitle() {
            if (phase() != Phase::Game)
                return;
            if (!fpcM_SearchByName(fpcNm_LOGO_SCENE_e))
                mDoRst_resetCallBack(-1, nullptr);
            saves::cancelPendingLoad();
            leaveGame();
            overlay().openMenu("/main");
        }

        void choosePlayStyle(const rapidjson::Document &doc) {
            const QolPreset preset =
                    stringMember(doc, "style") == "vanilla" ? QolPreset::Original : QolPreset::CourageReborn;
            if (const settings::Entry *entry = settings::findByTarget(&Config::enhancements.qol_preset.value))
                settings::set(*entry, static_cast<int>(preset));
            if (const settings::Entry *entry = settings::findByTarget(&Config::game.play_style_chosen.value))
                settings::set(*entry, true);
            settings::save();

            const auto menuEnabled = doc.FindMember("menuEnabled");
            if (menuEnabled != doc.MemberEnd() && menuEnabled->value.IsBool() && !menuEnabled->value.GetBool())
                startGame();
        }

        std::string catalogFailureJson(std::string_view id) {
            return buildJson([id](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("type");
                writer.String("mods/catalog-result");
                writer.Key("id");
                writeString(writer, id);
                writer.Key("ok");
                writer.Bool(false);
                writer.Key("message");
                writer.String("Mod catalog is unavailable");
                writer.EndObject();
            });
        }

        void appendCatalogFailureEvents(const rapidjson::Document &doc, std::vector<std::string> &events) {
            const auto entries = doc.FindMember("entries");
            if (entries == doc.MemberEnd() || !entries->value.IsArray())
                return;

            for (const rapidjson::Value &entry: entries->value.GetArray()) {
                if (entry.IsObject())
                    events.push_back(catalogFailureJson(stringMember(entry, "id")));
            }
        }

        std::string bootStateJson() {
            return buildJson([](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("phase");
                writer.String(phase() == Phase::Boot ? "menu" : "game");
                writer.Key("version");
                writer.String(APP_VERSION);
                writer.Key("assetsReady");
                writer.Bool(true);
                writer.Key("defaultIsoPath");
                writer.Null();
                writer.Key("playStyleChosen");
                writer.Bool(Config::game.play_style_chosen.value);
                writer.EndObject();
            });
        }

        const char *regionName() {
#if VERSION == VERSION_GCN_PAL
            return "PAL";
#elif VERSION == VERSION_GCN_JPN
            return "NTSC-J";
#else
            return "NTSC-U";
#endif
        }

        std::string gameStateJson() {
            return buildJson([](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("scene");
                writer.String(phase() == Phase::Boot ? "boot" : "field");
                writer.Key("paused");
                writer.Bool(phase() == Phase::Game && overlay().visible());
                writer.Key("fps");
                writer.Int(30);
                writer.Key("region");
                writer.String(regionName());
                writer.Key("buildHash");
                writer.String(APP_VERSION);
                writer.EndObject();
            });
        }

        bool keepInFileUrl(unsigned char c) {
#ifdef _WIN32
            if (c >= 0x80)
                return true;
#endif
            if (c < 0x80 && std::isalnum(c))
                return true;
            return c == '/' || c == ':' || c == '-' || c == '.' || c == '_' || c == '~';
        }

        std::string fileUrl(const std::filesystem::path &path) {
            const std::u8string generic = path.generic_u8string();
            std::string url = "file://";
            if (generic.empty() || generic.front() != u8'/')
                url += '/';
            for (const char8_t ch: generic) {
                const auto c = static_cast<unsigned char>(ch);
                if (keepInFileUrl(c)) {
                    url += static_cast<char>(c);
                    continue;
                }
                char escaped[4];
                std::snprintf(escaped, sizeof(escaped), "%%%02X", c);
                url += escaped;
            }
            return url;
        }

        void openUrl(const std::string &url) {
            if (!SDL_OpenURL(url.c_str()))
                LOG_WARN("failed to open {}: {}", url, SDL_GetError());
        }

        void openFolder(const std::filesystem::path &folder) {
            Paths::EnsureDirectory(folder);
            std::error_code ec;
            const std::filesystem::path absolute = std::filesystem::absolute(folder, ec);
            openUrl(fileUrl(ec ? folder : absolute));
        }

        void openModsFolder(const rapidjson::Document &doc) {
            std::filesystem::path folder = Paths::UserDirFolder(Config::paths.mods_folder.value);
            if (stringMember(doc, "folderType") == "texturepacks")
                folder /= RF_TEXPACK_SUBDIR;
            openFolder(folder);
        }

        bool hasWebScheme(std::string_view url) {
            const auto startsWith = [url](std::string_view scheme) {
                if (url.size() < scheme.size())
                    return false;
                for (std::size_t i = 0; i < scheme.size(); ++i) {
                    if (std::tolower(static_cast<unsigned char>(url[i])) != scheme[i])
                        return false;
                }
                return true;
            };
            return startsWith("http://") || startsWith("https://");
        }

        void openWebUrl(const rapidjson::Document &doc) {
            const std::string url(stringMember(doc, "url"));
            if (!hasWebScheme(url)) {
                LOG_WARN("system/open-url: refusing {}", url);
                return;
            }
            openUrl(url);
        }

        constexpr float kRebindGuardSeconds = 10.0f / 30.0f;
        constexpr float kRebindTimeoutSeconds = 290.0f / 30.0f;
        constexpr float kRespawnEventTimeoutSeconds = 8.0f;

        const char *bindingName(int action, int slot) {
            const char *name = InputConfig::getBindingDisplayName(Config::input.bindings[action][slot]);
            return name ? name : "";
        }

        std::string bindingsJson() {
            return buildJson([](JsonWriter &writer) {
                writer.StartArray();
                for (int action = 0; action < GC_ACTION_COUNT; ++action) {
                    writer.StartObject();
                    writer.Key("action");
                    writer.Int(action);
                    writer.Key("label");
                    writer.String(InputConfig::getActionName(action));
                    writer.Key("keyboard");
                    writer.String(bindingName(action, 0));
                    writer.Key("gamepad");
                    writer.String(bindingName(action, 1));
                    writer.EndObject();
                }
                writer.EndArray();
            });
        }

        const char *connectedControllerName() {
            for (int device = 0; device < RF_INPUT_MAX_GAMEPADS; ++device) {
                if (rfGamepadIsConnected(device)) {
                    const char *deviceName = rfGamepadGetName(device);
                    return deviceName ? deviceName : "";
                }
            }
            return nullptr;
        }

        std::string controllerJson() {
            const char *name = connectedControllerName();
            return buildJson([name](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("connected");
                writer.Bool(name != nullptr);
                writer.Key("name");
                writer.String(name ? name : "");
                writer.EndObject();
            });
        }

        std::string rebindResultJson(const char *status, int action, int slot, const char *displayName) {
            return buildJson([&](JsonWriter &writer) {
                writer.StartObject();
                writer.Key("type");
                writer.String("input/rebind-result");
                writer.Key("status");
                writer.String(status);
                writer.Key("action");
                writer.Int(action);
                writer.Key("slot");
                writer.Int(slot);
                if (displayName) {
                    writer.Key("displayName");
                    writer.String(displayName);
                }
                writer.EndObject();
            });
        }

        std::string takeCatalogPollJson(std::vector<std::string> &pending) {
            std::string json = "[";
            for (std::size_t i = 0; i < pending.size(); ++i) {
                if (i != 0)
                    json += ',';
                json += pending[i];
            }
            json += ']';
            pending.clear();
            return json;
        }
    } // namespace

    BridgeRouter::BridgeRouter() {
        settingsToken_ = settings::subscribe([this](const settings::Entry &entry) {
            pushEvent(changedEventJson(entry));
        });
    }

    BridgeRouter::~BridgeRouter() {
        settings::unsubscribe(settingsToken_);
    }

    void BridgeRouter::attach(creact::Host *host) {
        host_ = host;
    }

    void BridgeRouter::tick(float dt) {
        tickRebind(dt);
        tickRespawn(dt);
        saves::tickPendingLoad();
    }

    void BridgeRouter::pushEvent(const std::string &json) {
        if (host_)
            host_->pushEvent(json);
    }

    void BridgeRouter::startRebind(int action, int slot, std::string_view source) {
        if (action < 0 || action >= GC_ACTION_COUNT || slot < 0 || slot > 1)
            return;
        finishRebind("cancelled");

        rebind_.active = true;
        rebind_.action = action;
        rebind_.slot = slot;
        rebind_.keyboard = source != "gamepad";
        rebind_.gamepad = source != "keyboard";
        rebind_.guardSeconds = kRebindGuardSeconds;
        rebind_.remainingSeconds = kRebindTimeoutSeconds;
    }

    void BridgeRouter::cancelRebind() {
        finishRebind("cancelled");
    }

    void BridgeRouter::finishRebind(const char *status, const char *displayName) {
        if (!rebind_.active)
            return;
        const RebindCapture capture = rebind_;
        rebind_ = {};
        pushEvent(rebindResultJson(status, capture.action, capture.slot, displayName));
    }

    void BridgeRouter::tickRebind(float dt) {
        if (!rebind_.active)
            return;

        RF_InputBinding captured = RF_BindingNone();
        if (rebind_.guardSeconds > 0.0f) {
            rebind_.guardSeconds -= dt;
            input::PollBindingCapture(true, true, captured);
            return;
        }

        if (input::PollBindingCapture(rebind_.keyboard, rebind_.gamepad, captured)) {
            Config::input.applyRebind(rebind_.action, rebind_.slot, captured);
            Config::WriteConfig();
            finishRebind("captured", bindingName(rebind_.action, rebind_.slot));
            return;
        }

        rebind_.remainingSeconds -= dt;
        if (rebind_.remainingSeconds <= 0.0f)
            finishRebind("timeout");
    }

    void BridgeRouter::requestRespawn() {
        if (phase() != Phase::Game || !fpcM_SearchByName(fpcNm_PLAY_SCENE_e) || !dComIfGp_getPlayer(0))
            return;

        const char *stage = dComIfGp_getStartStageName();
        if (!stage || !stage[0]) {
            LOG_WARN("game/respawn-to-checkpoint: no start stage recorded");
            return;
        }

        respawn_.active = true;
        respawn_.stage = stage;
        respawn_.point = dComIfGp_getStartStagePoint();
        respawn_.room = dComIfGp_getStartStageRoomNo();
        respawn_.layer = dComIfGp_getStartStageLayer();
        respawn_.waitedSeconds = 0.0f;
        if (dComIfGp_event_runCheck())
            dComIfGp_event_reset();
        overlay().closeMenu();
    }

    void BridgeRouter::tickRespawn(float dt) {
        if (!respawn_.active || phase() != Phase::Game)
            return;
        if (mDoRst::isReset()) {
            respawn_ = {};
            return;
        }

        respawn_.waitedSeconds += dt;
        if (dComIfGp_event_runCheck() && respawn_.waitedSeconds < kRespawnEventTimeoutSeconds)
            return;

        const PendingRespawn respawn = respawn_;
        respawn_ = {};
        dComIfGp_setNextStage(respawn.stage.c_str(), respawn.point, respawn.room, respawn.layer);
    }

    void BridgeRouter::onDispatch(std::string_view json) {
        rapidjson::Document doc;
        doc.Parse(json.data(), json.size());
        if (doc.HasParseError() || !doc.IsObject())
            return;

        const auto type = doc.FindMember("type");
        if (type == doc.MemberEnd() || !type->value.IsString())
            return;

        const std::string_view kind(type->value.GetString(), type->value.GetStringLength());
        if (kind == "settings/set") {
            handleSettingsSet(doc);
        } else if (kind == "boot/continue") {
            saves::requestContinue();
            startGame();
        } else if (kind == "boot/new-game") {
            saves::cancelPendingLoad();
            startGame();
        } else if (kind == "save/load") {
            if (saves::requestLoad(stringMember(doc, "file"), intMember(doc, "slot", -1)))
                startGame();
        } else if (kind == "save/delete-file") {
            if (saves::deleteFile(stringMember(doc, "file")))
                pushEvent(saves::changedEventJson());
        } else if (kind == "boot/exit" || kind == "game/exit") {
            requestExit();
        } else if (kind == "game/resume" || kind == "menu/close") {
            if (phase() == Phase::Game)
                overlay().closeMenu();
        } else if (kind == "game/return-to-title") {
            returnToTitle();
        } else if (kind == "game/respawn-to-checkpoint") {
            requestRespawn();
        } else if (kind == "game/pause") {
            if (phase() == Phase::Game)
                overlay().openMenu("/pause");
        } else if (kind == "menu/open") {
            const std::string_view screen = stringMember(doc, "screen");
            if (phase() == Phase::Game)
                overlay().openMenu(screen.empty() ? std::string_view("/pause") : screen);
        } else if (kind == "play-style/choose") {
            choosePlayStyle(doc);
        } else if (kind == "ui/fatal-error") {
            LOG_ERROR("creact UI crashed: {} {}", stringMember(doc, "message"), stringMember(doc, "componentStack"));
            if (phase() == Phase::Boot)
                enterGame();
            overlay().closeMenu();
        } else if (kind == "save/open-folder") {
            openFolder(Paths::UserDirFolder(Config::paths.save_folder.value));
        } else if (kind == "mods/open-folder") {
            openModsFolder(doc);
        } else if (kind == "system/open-url") {
            openWebUrl(doc);
        } else if (kind == "input/rebind-start") {
            startRebind(intMember(doc, "action", -1), intMember(doc, "slot", -1), stringMember(doc, "source"));
        } else if (kind == "input/rebind-cancel") {
            cancelRebind();
        } else if (kind == "mods/fetch-catalog") {
            appendCatalogFailureEvents(doc, pendingCatalogEvents_);
        }
    }

    void BridgeRouter::onQuery(std::string name, std::string,
                               std::function<void(bool, std::string)> done) {
        if (!done)
            return;

        if (name == "settings/schema") {
            done(true, schemaJson());
            return;
        }
        if (name == "settings/values") {
            done(true, valuesJson());
            return;
        }
        if (name == "boot/state") {
            done(true, bootStateJson());
            return;
        }
        if (name == "game/state") {
            done(true, gameStateJson());
            return;
        }
        if (name == "ui/form-factor") {
            done(true, Config::game.ui_form_factor.value == 2
                           ? R"({"formFactor":"phone"})"
                           : R"({"formFactor":"desktop"})");
            return;
        }
        if (name == "ui/safe-area") {
            done(true, R"({"top":0,"right":0,"bottom":0,"left":0})");
            return;
        }
        if (name == "audio/menu-music-muted" || name == "menu/screenshot-backdrop") {
            done(true, "false");
            return;
        }
        if (name == "saves/list") {
            done(true, saves::listJson());
            return;
        }
        if (name == "mods/list" || name == "texturepacks/list") {
            done(true, "[]");
            return;
        }
        if (name == "input/bindings") {
            done(true, bindingsJson());
            return;
        }
        if (name == "input/controller") {
            done(true, controllerJson());
            return;
        }
        if (name == "mods/catalog-poll") {
            done(true, takeCatalogPollJson(pendingCatalogEvents_));
            return;
        }

        done(false, "unhandled query: " + name);
    }
} // namespace cr::ui
