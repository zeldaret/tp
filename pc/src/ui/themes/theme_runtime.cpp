#include "cr/ui/themes/runtime.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/service_locator.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/session.hpp"
#include "cr/ui/themes/archive.hpp"
#include "cr/ui/themes/paths.hpp"
#include "cr/ui/themes/registry.hpp"
#include "cr/ui/ui_audio.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#ifdef __SWITCH__
#include <fmt/format.h>
#else
#include <spdlog/fmt/fmt.h>
#endif

#include <optional>
#include <string>

namespace cr::ui::themes {
    namespace {
        std::optional<Theme> sActive;

        Overlay::Config overlayConfig(const Theme &theme) {
            Overlay::Config config;
            config.assetsRoot = theme.root;
            config.engineRoot = builtInDir();
            config.bundleCachePath = Paths::UserDirFolder(::Config::paths.shader_cache.value) / ("ui." + theme.id + ".bundle.qbc");
            return config;
        }

        void markActive(const Theme &theme) {
            sActive = theme;
            LOG_INFO("ui theme {} ({}) from {}", theme.id, theme.name, theme.root.string());
        }

        bool openWith(const Theme &theme) {
            if (!overlay().open(overlayConfig(theme)))
                return false;
            markActive(theme);
            return true;
        }

        bool reopenWith(const Theme &theme) {
            sActive.reset();
            if (!overlay().reopen(overlayConfig(theme)))
                return false;
            markActive(theme);
            return true;
        }

        void showScreenForPhase() {
            if (phase() == Phase::Boot)
                overlay().openMenu("/main");
            else if (overlay().visible())
                overlay().openMenu("/pause");
            else
                overlay().pushEvent(R"({"type":"menu/close"})");
        }

        void abandonUi() {
            LOG_ERROR("no ui theme could be opened, continuing without the creact UI");
            overlay().closeMenu();
            if (phase() == Phase::Boot)
                enterGame();
        }

        void reportCrash(const std::string &themeName, std::string_view reason) {
            cr::platform::IPlatform *platform = cr::core::service_locator::GetPlatform();
            if (!platform)
                return;
            const std::string message =
                fmt::format("The UI theme \"{}\" crashed and the default theme was restored.\n\n{}", themeName, reason);
            platform->ShowSimpleMessageBox(cr::platform::IPlatform::MessageBoxFlags::MSG_WARNING, GAME_TITLE,
                                           message.c_str(), nullptr);
        }

        void restoreDefault(const std::string &crashedName, const std::string &reason) {
            if (sActive && sActive->id == kDefaultId)
                return;
            LOG_ERROR("ui theme {} crashed ({}), restoring {}", crashedName, reason, kDefaultId);
            stopTracks(0.0f);
            const std::optional<Theme> fallback = find(kDefaultId);
            if (!fallback || !reopenWith(*fallback)) {
                abandonUi();
                return;
            }
            overlay().defer(showScreenForPhase);
            reportCrash(crashedName, reason);
        }

        bool openDefault() {
            const std::optional<Theme> fallback = find(kDefaultId);
            if (!fallback) {
                LOG_ERROR("built-in ui theme {} is missing from {}", kDefaultId, builtInDir().string());
                return false;
            }
            return openWith(*fallback);
        }

        void applySwitch(const Theme &theme) {
            stopTracks(0.0f);
            if (reopenWith(theme)) {
                overlay().defer(showScreenForPhase);
                return;
            }
            if (theme.id == kDefaultId) {
                abandonUi();
                return;
            }
            restoreDefault(theme.name, overlay().error());
        }
    }

    const Theme *active() {
        return sActive ? &*sActive : nullptr;
    }

    std::string_view activeId() {
        return sActive ? std::string_view(sActive->id) : std::string_view();
    }

    bool openOverlay() {
        pruneUnpacked();

        const std::string &wanted = ::Config::game.ui_theme.value;
        const std::optional<Theme> theme = find(wanted);
        if (!theme) {
            LOG_WARN("ui theme {} is missing or invalid, falling back to {}", wanted, kDefaultId);
            return openDefault();
        }
        if (openWith(*theme))
            return true;
        if (theme->id == kDefaultId)
            return false;

        const std::string reason = overlay().error();
        LOG_ERROR("ui theme {} failed to open ({}), falling back to {}", theme->id, reason, kDefaultId);
        if (!openDefault())
            return false;
        reportCrash(theme->name, reason);
        return true;
    }

    void configureOverlay() {
        std::optional<Theme> theme = find(::Config::game.ui_theme.value);
        if (!theme)
            theme = find(kDefaultId);
        if (!theme)
            return;
        overlay().configure(overlayConfig(*theme));
        markActive(*theme);
    }

    void switchTo(const Theme &theme) {
        overlay().defer([theme] { applySwitch(theme); });
    }

    bool recoverFromCrash(std::string_view reason) {
        if (!sActive || sActive->id == kDefaultId)
            return false;
        overlay().defer([name = sActive->name, reason = std::string(reason)] { restoreDefault(name, reason); });
        return true;
    }
}
