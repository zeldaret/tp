#ifdef _WIN32
#include "cr/core/platform/windows.hpp"
#else
#include <unistd.h>
#include <cstdio>
#endif

#if defined(_M_IX86) || defined(_M_X64) || defined(__i386__) || defined(__x86_64__)
#include <xmmintrin.h>
#include <pmmintrin.h>
#endif

static void pcSetDenormalFlush(void) {
#if defined(_M_IX86) || defined(_M_X64) || defined(__i386__) || defined(__x86_64__)
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
#elif defined(__aarch64__)
    unsigned long long fpcr;
    __asm__ __volatile__("mrs %0, fpcr" : "=r"(fpcr));
    fpcr |= (1ULL << 24);
    __asm__ __volatile__("msr fpcr, %0" : : "r"(fpcr));
#endif
}

#if PLATFORM_IOS || PLATFORM_ANDROID
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#endif
#if PLATFORM_IOS
static int ios_main(int argc, char* argv[]);
#endif

#include "rainfall/render/rf/renderer.h"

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

#include "cr/platform/platform_factory.hpp"
#include "cr/core/service_locator.hpp"

#include "cr/boot/assets/setup.hpp"
#include "cr/core/input/setup.hpp"

#include "gcesfa/gcesfa.hpp"

void runStaticInit() {
    // this specific font is embedded as a raw byte-array rather than read from disk.
    // we swap it in memory via. a pointer to the data + the size of the data
    gcesfa::InMemorySwap(
        cr::assets::registry,
        "bfn",
        JUTResFONT_Ascfont_fix12,
        JUTResFONT_Ascfont_fix12_size);
}

void run(int argc, char* argv[], std::unique_ptr<cr::platform::IPlatform>& platform) {
    tp_init(argc,argv);

    constexpr uint64_t FRAME_NS = 1001000000000ULL / 30000;
    uint64_t lastTickNs = platform->GetTickNS();
    uint64_t nextFrameNs = lastTickNs;

    while (rfRendererProcessEvents()) {
        uint64_t frameStart = platform->GetTickNS();

        /*float dt = (float)((double)(frameStart - lastTickNs) / 1.0e9);
        lastTickNs = frameStart;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.25f) dt = 0.25f;*/

        cr::input::Tick();

        VIWaitForRetrace();
        rfRendererBeginFrame();
        tp_frame();
        rfRendererEndFrame();

        nextFrameNs += FRAME_NS;

        uint64_t now = platform->GetTickNS();
        if (now < nextFrameNs) {
            platform->DelayNS(nextFrameNs - now);
        } else if (now - nextFrameNs > 4 * FRAME_NS) {
            nextFrameNs = now;
        }
    }

    rfRendererShutdown();
}

#if PLATFORM_ANDROID
extern "C" int SDL_main(int argc, char* argv[]);
int SDL_main(int argc, char* argv[]) {
#elif PLATFORM_IOS
int main(int argc, char* argv[]) {
    return SDL_RunApp(argc, argv, ios_main, NULL);
}
static int ios_main(int argc, char* argv[]) {
#else
int main(int argc, char* argv[]) {
#endif
    pcSetDenormalFlush();

    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    LOG_INFO("Starting Courage Reborn...");

#ifdef DEBUG
    spdlog::set_level(spdlog::level::debug);
#endif

    std::unique_ptr<cr::platform::IPlatform> platform = cr::platform::CreatePlatform();
    if (!platform) {
        LOG_ERROR("Failed to create platform, aborting...");
        return 1;
    }
    cr::core::service_locator::ProvidePlatform(platform.get());

    if (!platform->Initialize()) {
        LOG_ERROR("Failed to initialize platform {}, aborting...", platform->GetName().c_str());
        return 1;
    }

    cr::args::Config config = cr::args::parse(argc, argv);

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
    RFRendererConfig rfConfig = platform->CreateRainfallConfig(shader_cache, config.backend);

	if (!rfRendererInit(&rfConfig)) {
		exit(1);
	}

    cr::input::Initialize();
    cr::rf::initCard();

    runStaticInit();
    run(argc, argv, platform);

    platform->Shutdown();

    return 0;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    return main(__argc, __argv);
}
#endif
