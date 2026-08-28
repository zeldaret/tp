#include "m_Do/m_Do_main.h"
#include <SDL3/SDL.h>

#include "cr/boot/arguments.hpp"
#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

static void initSDLMeta() {
    SDL_SetAppMetadata(APP_NAME, APP_VERSION, nullptr);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING, APP_NAME);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, MAC_BUNDLE_ID);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, "https://github.com/Linifadomra");
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");
}

void run(int argc, const char* argv[]) {
    tp_main(argc,argv);
}

int main(int argc, const char* argv[]) {
    LOG_INFO("Starting Courage Reborn...");

#ifdef DEBUG
    spdlog::set_level(spdlog::level::debug); 
#endif

    cr::args::Config config = cr::args::parse(argc, argv);

    run(argc,argv);

    #ifdef _WIN32
    ExitProcess(0);
    #else
    _Exit(0);
    #endif
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    return main(__argc, __argv);
}
#endif
