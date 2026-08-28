#include <SDL3/SDL.h>
#ifndef _WIN32
#include <unistd.h>
#endif

#include "cr/boot/arguments.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "cr/cr.hpp"
#include "cr/core/dol/assets.hpp"
#include "cr/core/paths.hpp"

#include "dolphin/dvd.h"

#include "m_Do/m_Do_main.h"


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

    cr::debug::installCrashHandler();
    cr::debug::installEmergencyExit();

#ifdef DEBUG
    spdlog::set_level(spdlog::level::debug); 
#endif

    cr::args::Config config = cr::args::parse(argc, argv);

    initSDLMeta();
#if defined(__APPLE__) || defined(__linux__)
	if (const char* base = SDL_GetBasePath()) {
		chdir(base);
	}
#endif

    if (!Config::ConfigExists()) {
        Config::WriteConfig();
    } else {
        Config::ParseConfig();
    }

    if (!cr::assets::setup(config.disc_location)) {
        LOG_ERROR("Asset setup failed.");
        exit(1);
    }

    std::string gameData = Paths::UserDirFolder(Config::paths.game_folder).string();
    DVDSetRoot(gameData.c_str());

    if (!cr::dol::init(gameData.c_str())) {
        LOG_INFO("DOL assets failed to initialize..?");
        exit(1);
    }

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
