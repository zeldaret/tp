#include <SDL3/SDL.h>
#include "gcesfa/gcesfa.hpp"
#ifdef _WIN32
#include "cr/core/platform/windows.hpp"
#else
#include <unistd.h>
#include <cstdio>
#endif

#include "rainfall/render/rf/rf_renderer.h"

#include "cr/boot/arguments.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "cr/cr.hpp"
#include "cr/core/dol/assets.hpp"
#include "cr/core/paths.hpp"

#include "dolphin/dvd.h"
#include "dolphin/vi/vifuncs.h"

#include "m_Do/m_Do_main.h"
#include "JSystem/JUtility/JUTResFont.h"

static void initSDLMeta() {
    SDL_SetAppMetadata(APP_NAME, APP_VERSION, nullptr);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING, APP_NAME);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, MAC_BUNDLE_ID);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, "https://github.com/Linifadomra");
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");
}

void runStaticInit() {
    // this specific font is embedded as a raw byte-array rather than read from disk.
    // we swap it in memory via. a pointer to the data + the size of the data
    gcesfa::InMemorySwap(
        cr::assets::registry, 
        "bfn", 
        &JUTResFONT_Ascfont_fix12,
        JUTResFONT_Ascfont_fix12_size
    );
}

void run(int argc, char* argv[]) {
    tp_init(argc,argv);

    constexpr Uint64 FRAME_NS = 1000000000ULL / 30;
    Uint64 lastTickNs = SDL_GetTicksNS();

    while (rfRendererProcessEvents()) {
        Uint64 frameStart = SDL_GetTicksNS();

        /*float dt = (float)((double)(frameStart - lastTickNs) / 1.0e9);
        lastTickNs = frameStart;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.25f) dt = 0.25f;*/

        cr::rf::input::tick();

        VIWaitForRetrace();
        rfRendererBeginFrame();
        tp_frame();
        rfRendererEndFrame();

        Uint64 elapsed = SDL_GetTicksNS() - frameStart;

        if (elapsed < FRAME_NS) {
            SDL_DelayNS(FRAME_NS - elapsed);
        }
    }

    rfRendererShutdown();
}

int main(int argc, char* argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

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

    std::string shader_cache = Paths::UserDirFolder(Config::paths.shader_cache).string();
    LOG_INFO("Shader cache: {}", shader_cache);
    RFRendererConfig rfConfig = cr::rf::initConfig(shader_cache, config.backend);

	if (!rfRendererInit(&rfConfig)) {
		exit(1);
	}

    cr::rf::input::init();
    cr::rf::initCard();

    runStaticInit();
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
