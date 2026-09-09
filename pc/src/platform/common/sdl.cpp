#include "cr/platform/common/sdl.hpp"

#include <SDL3/SDL.h>

namespace cr::platform::common {
    void sdl::InitializeSDLMeta() {
        SDL_SetAppMetadata(APP_NAME, APP_VERSION, nullptr);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING, APP_NAME);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, MAC_BUNDLE_ID);
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, "https://github.com/Linifadomra");
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");
    }

    void dialogs::ShowOpenFileDialog(Callback callback, void* userdata, void* window, const FileFilter* filters, int nfilters, const char* default_location, bool allow_many) {
        SDL_ShowOpenFileDialog(
            reinterpret_cast<SDL_DialogFileCallback>(callback),
            userdata,
            static_cast<SDL_Window*>(window),
            reinterpret_cast<const SDL_DialogFileFilter*>(filters),
            nfilters,
            default_location,
            allow_many
        );
    }

    void dialogs::ShowOpenFolderDialog(Callback callback, void* userdata, void* window, const char* default_location, bool allow_many) {
        SDL_ShowOpenFolderDialog(
            reinterpret_cast<SDL_DialogFileCallback>(callback),
            userdata,
            static_cast<SDL_Window*>(window),
            default_location,
            allow_many
        );
    }
}