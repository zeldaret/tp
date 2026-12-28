#include "cr/platform/impl/platform_linux.hpp"

#include "cr/platform/common/embedded_window_icon.hpp"
#include "cr/platform/common/signal_crash.hpp"

#include <span>
#include <string>

#include <SDL3/SDL.h>

namespace cr::platform::impl {

    std::string PlatformLinux::GetName() const {
        return "Linux (SDL)";
    }

    void PlatformLinux::OnWindowCreated() {
        SDL_Window* window = static_cast<SDL_Window*>(rainfall::renderer::getWindow().getNativeHandle());
        std::span<const unsigned char> iconData = cr::platform::common::embeddedWindowIcon();
        SDL_Surface* icon = SDL_LoadBMP_IO(SDL_IOFromConstMem(iconData.data(), iconData.size()), true);
        if (!icon)
            return;

        SDL_SetWindowIcon(window, icon);
        SDL_DestroySurface(icon);
    }

    void PlatformLinux::InstallCrashHandler() {
        cr::platform::common::signal_crash::install();
    }
}
