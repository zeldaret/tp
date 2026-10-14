#ifdef _WIN32
#include "cr/core/platform/windows.hpp"
#else
#include <unistd.h>
#include <cstdio>
#endif


#if PLATFORM_IOS || PLATFORM_ANDROID
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#endif
#if PLATFORM_IOS
static int ios_main(int argc, char* argv[]);
#endif

#include "rainfall/render/rf/renderer.h"
#include "rainfall/dev/overlay.h"

#include "cr/boot/arguments.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "cr/cr.hpp"
#include "cr/core/dol/assets.hpp"
#include "cr/core/game_version.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/render/render.hpp"
#include "cr/mod/texture_pack.hpp"
#include "cr/patching/blo_patcher.hpp"
#include "cr/core/frames/frame_pacer.hpp"
#include "cr/interp/interp.hpp"
#include "cr/debug/dev/save_states.hpp"

#include "dolphin/dvd.h"
#include "dolphin/vi/vifuncs.h"

#include "m_Do/m_Do_main.h"
#include "JSystem/JUtility/JUTResFont.h"

#include "cr/platform/platform_factory.hpp"
#include "cr/core/service_locator.hpp"
#if CR_UI_CREACT
#include "cr/ui/overlay.hpp"
#endif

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

extern "C" bool s_turboInput;

namespace {

constexpr int MAX_TICKS_PER_FRAME = 4;

void runLegacy(cr::core::FramePacer& rPacer) {
    uint64_t lastTickNs = rPacer.beginFrame();

    while (rfRendererProcessEvents()) {
        const uint64_t frameStart = rPacer.beginFrame();

        cr::input::Tick();
        cr::render::tickViewport();

        float dt = (float)((double)(frameStart - lastTickNs) / 1.0e9);
        lastTickNs = frameStart;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.25f) dt = 0.25f;
#if CR_UI_CREACT
        cr::ui::overlay().tick(dt);
#endif

        VIWaitForRetrace();
        rfRendererBeginFrame();
        tp_frame();
        rfRendererEndFrame();

        rPacer.setSpeed(s_turboInput ? Config::display.turbo_speed.value : 1.0f);
        rPacer.endFrame(frameStart);
    }
}

void runInterpolated(cr::core::FramePacer& rPacer) {
    using cr::core::SIM_FRAME_NS;

    uint64_t lastNs = rPacer.beginFrame();
    uint64_t accumulator = SIM_FRAME_NS;

    while (rfRendererProcessEvents()) {
        const uint64_t frameStart = rPacer.beginFrame();

        const uint64_t delta = frameStart - lastNs;
        lastNs = frameStart;
        const uint64_t step = delta > MAX_TICKS_PER_FRAME * SIM_FRAME_NS ? SIM_FRAME_NS : delta;
        accumulator += s_turboInput ? static_cast<uint64_t>(static_cast<double>(step) * Config::display.turbo_speed.value) : step;

        cr::render::tickViewport();

#if CR_UI_CREACT
        cr::ui::overlay().tick(std::min(static_cast<float>(static_cast<double>(delta) / 1.0e9), 0.25f));
#endif

        VIWaitForRetrace();
        rfRendererBeginFrame();

        bool ticked = false;
        for (int steps = 0; accumulator >= SIM_FRAME_NS && steps < MAX_TICKS_PER_FRAME; steps++) {
            accumulator -= SIM_FRAME_NS;
            cr::render::clearAspectOverride();
            cr::input::Tick();
            tp_tick();
            ticked = true;
        }
        if (accumulator >= SIM_FRAME_NS) {
            accumulator = 0;
        }

        const float alpha = static_cast<float>(static_cast<double>(accumulator) / static_cast<double>(SIM_FRAME_NS));
        tp_draw(alpha, ticked);
        rfRendererEndFrame();

        rPacer.endFrame(frameStart);
    }
}

}  // namespace

void run(int argc, char* argv[], std::unique_ptr<cr::platform::IPlatform>& platform) {
    tp_init(argc, argv);

    rfRendererSetVSync(Config::display.vsync.value);

    const bool interpolate = Config::display.frame_interpolation.value;
    cr::core::FramePacer pacer(*platform, interpolate ? Config::display.fps_limit.value : 30);

    if (interpolate) {
        pacer.followLimit(&Config::display.fps_limit.value);
        cr::interp::setEnabled(true);
        runInterpolated(pacer);
    } else {
        runLegacy(pacer);
    }

#if CR_UI_CREACT
    cr::ui::overlay().close();
#endif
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

    if (!cr::game::Init(gameData)) {
        LOG_ERROR("Could not determine which version of the game is installed.");
        exit(1);
    }

    if (cr::game::IsWii()) {
        LOG_ERROR("{} game data is installed, but Wii discs are not supported yet.",
                  cr::game::Name(cr::game::Current()));
        platform->ShowSimpleMessageBox(
            cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
            "Wii Discs Not Supported",
            "The installed game data came from a Wii disc, which is not supported yet. "
            "Delete the game data folder and extract a GameCube disc image instead.",
            nullptr);
        exit(1);
    }

    cr::game::ApplyLanguage();

    if (!cr::dol::init(gameData.c_str())) {
        LOG_INFO("DOL assets failed to initialize..?");
        exit(1);
    }

    std::string shader_cache = Paths::UserDirFolder(Config::paths.shader_cache).string();
    LOG_INFO("Shader cache: {}", shader_cache);
    RFRendererConfig rfConfig = platform->CreateRainfallConfig(shader_cache, config.backend);
#if CR_UI_CREACT
    cr::ui::overlay().installHooks(rfConfig);
#endif

	rfRendererSetClipDepthRemapEnabled(1);
	if (!rfRendererInit(&rfConfig)) {
		exit(1);
	}

    rfRendererSetVSync(Config::display.vsync.value);
#if RAINFALL_DEV_MODE
    rfDevOverlaySetFpsCounterVisible(Config::display.fps_counter.value);
#endif

#if CR_UI_CREACT
    cr::ui::Overlay::Config uiConfig;
    uiConfig.assetsRoot = std::filesystem::path(Paths::GetLaunchDir()) / "ui";
    uiConfig.bundleCachePath = Paths::UserDirFolder(Config::paths.shader_cache) / "ui.bundle.qbc";
    if (!cr::ui::overlay().open(uiConfig)) {
        LOG_ERROR("creact overlay failed to open: {}", cr::ui::overlay().error());
    }
#endif

    cr::input::Initialize();
    cr::rf::initCard();

    cr::texpack::init();
    cr::patching::initBloPatches();
    cr::dev::savestates::loadFromDisk();
    cr::render::init();

    runStaticInit();
    run(argc, argv, platform);

    cr::texpack::shutdown();

    platform->Shutdown();

    return 0;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    return main(__argc, __argv);
}
#endif
