#include "cr/report/facts.hpp"

#include "cr/debug/dev/warp_targets.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/platform/common/crash_handler.hpp"
#include "cr/platform/common/privacy.hpp"

#include "d/d_com_inf_game.h"

#include "rainfall/render/rf/renderer.h"

#ifndef __SWITCH__
#include <SDL3/SDL_gpu.h>
#endif

#include <atomic>
#include <fstream>
#include <iterator>
#include <string_view>

namespace cr::report::facts {
    namespace {
        namespace crash_handler = platform::common::crash_handler;
        using Json = nlohmann::json;

        constexpr std::string_view kMenuPlace = "Menu";
        constexpr std::size_t kMaxModsBytes = 16000;

        std::atomic<bool> modsChanged{true};
        int modSubscription = 0;
        std::string trackedStage;
        int trackedRoom = 0;
        bool trackedMenu = false;

        std::string graphicsName() {
            const char *backend = rainfall::renderer::getBackend();
            std::string name = backend ? backend : "";
#ifndef __SWITCH__
            if (auto *device = static_cast<SDL_GPUDevice *>(rainfall::renderer::getDevice())) {
                const char *card = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device), SDL_PROP_GPU_DEVICE_NAME_STRING, "");
                const char *driver = SDL_GetGPUDeviceDriver(device);
                if (card && *card)
                    name = card + (driver ? " (" + std::string(driver) + ")" : std::string());
            }
#endif
            return name;
        }

        void trackMenu() {
            if (trackedMenu)
                return;
            trackedMenu = true;
            trackedStage.clear();
            crash_handler::setPlace(kMenuPlace);
        }

        void trackStage() {
            const char *stage = dComIfGp_getStartStageName();
            const int room = dComIfGp_roomControl_getStayNo();
            if (!stage || (!trackedMenu && trackedStage == stage && trackedRoom == room))
                return;

            trackedMenu = false;
            trackedStage = stage;
            trackedRoom = room;
            const char *name = dev::warptargets::StageName(stage);
            std::string place = name ? name : stage;
            if (room >= 0)
                place += ", room " + std::to_string(room);
            crash_handler::setPlace(place);
        }

        void trackMods() {
            if (!modsChanged.exchange(false))
                return;
            Json listed = mods();
            while (!listed.empty() && listed.dump(-1, ' ', false, Json::error_handler_t::replace).size() > kMaxModsBytes)
                listed.erase(listed.size() - 1);
            crash_handler::setModsJson(listed.dump(-1, ' ', false, Json::error_handler_t::replace));
        }
    }

    void start() {
        crash_handler::setGraphics(graphicsName());
        modSubscription = mod::subscribeChanged([] { modsChanged = true; });
    }

    void stop() {
        mod::unsubscribeChanged(modSubscription);
    }

    void track(bool gameRunning) {
        trackMods();
        if (gameRunning)
            trackStage();
        else
            trackMenu();
    }

    Json mods() {
        Json enabled = Json::array();
        for (const mod::ModInfo &info: mod::listMods()) {
            if (info.enabled)
                enabled.push_back({{"id", info.id}, {"name", info.name}, {"version", info.version}});
        }
        return enabled;
    }

    std::string settings() {
        std::ifstream file(crash_handler::GetConfigPath(), std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        return platform::common::privacy::redact(text);
    }
}
