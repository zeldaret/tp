#include "cr/core/frames/vdt.hpp"
#include <chrono>
#ifdef _WIN32
#define NOMINMAX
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
static int ios_main(int argc, char *argv[]);
#endif

#include "rainfall/render/rf/renderer.h"
#include "rainfall/render/rf/render.hpp"
#include "rainfall/dev/crash.h"
#include "rainfall/dev/overlay.h"

#include <algorithm>
#include <cstdlib>

#include "cr/audio/volume.hpp"
#include "cr/boot/arguments.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include "cr/cr.hpp"
#include "cr/audio/demo_sync.hpp"
#include "cr/core/discord/discord.hpp"
#include "cr/core/dol/assets.hpp"
#include "cr/core/game_version.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/core/render/render.hpp"
#include "cr/freecam/freecam.hpp"
#include "cr/mod/runtime.hpp"
#include "cr/mod/texture_pack.hpp"
#include "cr/patching/blo_patcher.hpp"
#include "cr/core/frames/frame_pacer.hpp"
#include "cr/interp/interp.hpp"
#include "cr/debug/dev/save_states.hpp"
#include "cr/debug/dev/frame_control.hpp"
#include "cr/core/settings/settings.hpp"

#include "dolphin/dvd.h"
#include "dolphin/vi/vifuncs.h"

#include "d/d_lib.h"
#include "m_Do/m_Do_main.h"
#include "JSystem/JUtility/JUTResFont.h"

#include "cr/platform/platform_factory.hpp"
#include "cr/core/service_locator.hpp"
#if CR_UI_CREACT
#ifndef __SWITCH__
#include <SDL3/SDL.h>
#endif
#include "cr/platform/common/crash_handler.hpp"
#include "cr/platform/common/process.hpp"
#include "cr/report/facts.hpp"
#include "cr/report/report.hpp"
#include "cr/utility/log_ring.hpp"
#include "cr/ui/collect_model.hpp"
#include "cr/ui/overlay.hpp"
#include "cr/ui/session.hpp"
#include "cr/ui/setup.hpp"
#include "cr/ui/themes/runtime.hpp"
#include "cr/updater/updater.hpp"
#endif
#if CR_UI_CREACT && PC_MOD
#include "cr/modbrowser/browser.hpp"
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
    constexpr uint64_t kIdlePollNs = 8000000ULL;
    constexpr int MAX_TICKS_PER_FRAME = 4 * cr::vdt::MAX_SIM_RATE / 30;

    uint64_t workNsSince(std::chrono::steady_clock::time_point start) {
        return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count());
    }

    bool gameRunning() {
#if CR_UI_CREACT
        return cr::ui::phase() == cr::ui::Phase::Game;
#else
        return true;
#endif
    }

    bool pauseMenuOpen() {
#if CR_UI_CREACT
        return cr::ui::overlay().visible();
#else
        return false;
#endif
    }

    bool clockHeld = false;

    void holdGameClock(bool hold) {
        if (hold == clockHeld) {
            return;
        }
        if (hold) {
            if (dLib_time_c::m_timeStopped) {
                return;
            }
            dLib_time_c::stopTime();
        } else {
            dLib_time_c::startTime();
        }
        clockHeld = hold;
    }

    const char *backendName(int choice) {
#if defined(__ANDROID__) && HAS_OPENGL_BACKEND
        return "opengl";
#endif
        switch (choice) {
            case BackendChoice::SDL3_GPU:
                return "sdl3gpu";
#if HAS_OPENGL_BACKEND
            case BackendChoice::OPENGL:
                return "opengl";
#endif
            default:
                return "auto";
        }
    }

    bool exitRequested() {
#if CR_UI_CREACT
        return cr::ui::exitRequested();
#else
        return false;
#endif
    }

    void presentOverlayOnly(cr::platform::IPlatform &platform, uint64_t frameStart, float dt, bool gameInitialized) {
#if CR_UI_CREACT
        cr::ui::Overlay &ui = cr::ui::overlay();
        const bool drawCollectModel = gameInitialized && cr::ui::collectModel::shown();
        if (drawCollectModel) {
            ui.requestRedraw();
        }
        if (ui.needsRedraw()) {
            rainfall::renderer::beginFrame();
            if (drawCollectModel) {
                cr::ui::collectModel::render(dt);
            }
            rainfall::renderer::endFrame();
        }
        const double intervalNs = ui.frameIntervalSeconds() * 1.0e9;
        const double deadlineNs = static_cast<double>(ui.nextDeadlineSeconds()) * 1.0e9;
        const double waitNs = std::clamp(deadlineNs, intervalNs,
                                         (std::max)(intervalNs, static_cast<double>(kIdlePollNs)));
        const uint64_t wakeNs = frameStart + static_cast<uint64_t>(waitNs);
        const uint64_t now = platform.GetTickNS();
        if (now < wakeNs) {
            platform.DelayNS(wakeNs - now);
        }
#else
        (void) platform;
        (void) frameStart;
        (void) dt;
        (void) gameInitialized;
#endif
    }

#if CR_UI_CREACT
    template<typename Finished>
    bool runOverlayUntil(cr::platform::IPlatform &platform, const Finished &finished) {
        uint64_t lastNs = platform.GetTickNS();
        while (!finished()) {
            if (!rainfall::renderer::processEvents() || exitRequested()) {
                return false;
            }

            const uint64_t frameStart = platform.GetTickNS();
            const float dt = std::min(static_cast<float>(static_cast<double>(frameStart - lastNs) / 1.0e9), 0.25f);
            lastNs = frameStart;

            cr::ui::overlay().tick(dt);
            presentOverlayOnly(platform, frameStart, dt, false);
        }
        return true;
    }

    void showCrashMessage(cr::platform::IPlatform &platform) {
        const std::string message = "The game has crashed.\n\nThe report was saved in\n" + cr::report::state().folder.string();
        platform.ShowSimpleMessageBox(cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR, "Courage Reborn has crashed", message.c_str(), nullptr);
    }

    bool runCrashScreen(cr::platform::IPlatform &platform) {
        cr::ui::Overlay &ui = cr::ui::overlay();
        cr::ui::showCrash();
        if (!cr::ui::themes::openDefault()) {
            LOG_ERROR("crash screen failed to open: {}", ui.error());
            cr::ui::hideCrash();
            showCrashMessage(platform);
            return true;
        }

        ui.setVisible(true);
        const bool stayed = runOverlayUntil(platform, [&ui] { return cr::report::crashLeft() || !ui.opened(); });
        ui.close();
        cr::ui::hideCrash();
        return stayed;
    }

    bool showPendingCrash(cr::platform::IPlatform &platform) {
        if (!cr::report::openPendingCrash()) {
            return true;
        }
        cr::platform::common::crash_handler::setReporterEnabled(false);
        const bool stayed = runCrashScreen(platform);
        cr::report::closeCrash();
        cr::platform::common::crash_handler::setReporterEnabled(true);
        return stayed;
    }

    void readReporterConfig() {
        try {
            if (Config::ConfigExists()) {
                Config::ParseConfig();
            }
        } catch (const std::exception &error) {
            LOG_WARN("crash screen: could not read the config: {}", error.what());
        }
        Config::display.window_mode.value = static_cast<int>(WindowMode::WINDOWED);
    }

    void bringWindowToFront() {
#ifndef __SWITCH__
        SDL_SetHint(SDL_HINT_FORCE_RAISEWINDOW, "1");
        SDL_RaiseWindow(static_cast<SDL_Window *>(rainfall::renderer::getWindow().getNativeHandle()));
#endif
    }

    int runCrashReporter(const std::string &reportName) {
        cr::platform::common::crash_handler::setReporterEnabled(false);
        Config::setReadOnly();
        cr::log_ring::copyTo(cr::platform::common::crash_handler::crashFolder() / reportName / "reporter.log");

        std::unique_ptr<cr::platform::IPlatform> platform = cr::platform::CreatePlatform();
        if (!platform) {
            return 1;
        }
        cr::core::service_locator::ProvidePlatform(platform.get());
        if (!platform->Initialize() || !cr::report::openCrash(reportName)) {
            return 1;
        }

        readReporterConfig();
        std::string shaderCache = Paths::UserDirFolder(Config::paths.shader_cache).string();
        std::string backend = backendName(Config::display.backend.value);
        rainfall::RendererConfig rendererConfig = platform->CreateRainfallConfig(shaderCache, backend);
        cr::ui::overlay().installHooks(rendererConfig);
        if (!rainfall::renderer::init(&rendererConfig)) {
            showCrashMessage(*platform);
            return 1;
        }
        rainfall::dev::crashHandlerRemove();
        platform->OnWindowCreated();
        rainfall::renderer::setVSync(true);
        bringWindowToFront();

        runCrashScreen(*platform);
        cr::report::shutdown();
        rainfall::renderer::shutdown();
        if (cr::report::restartWanted() && !cr::platform::common::process::startGame()) {
            LOG_ERROR("could not start the game again");
        }
        platform->Shutdown();
        return 0;
    }
#endif

#if CR_UI_CREACT && !PLATFORM_IOS && !PLATFORM_ANDROID
    bool runSetupScreen(cr::platform::IPlatform &platform, const std::string &discLocation) {
        if (!discLocation.empty()) {
            cr::ui::setup::extract(discLocation);
        }
        return runOverlayUntil(platform, cr::ui::setup::finished);
    }
#endif

    bool installGameData(cr::platform::IPlatform &platform, const std::string &discLocation) {
#if CR_UI_CREACT && !PLATFORM_IOS && !PLATFORM_ANDROID
        if (cr::ui::overlay().opened() && cr::ui::phase() == cr::ui::Phase::Boot) {
            return runSetupScreen(platform, discLocation);
        }
#else
        (void) platform;
#endif
        return cr::assets::installWithDialogs(discLocation);
    }

    void runFrames(int argc, char* argv[], cr::platform::IPlatform& platform, cr::core::FramePacer& rPacer) {
        bool gameInitialized = false;
        uint64_t stepNs = cr::vdt::getStepNs();
        uint64_t lastNs = rPacer.beginFrame();
        uint64_t accumulator = stepNs;

        while (rainfall::renderer::processEvents() && !exitRequested()) {
            const uint64_t frameStart = rPacer.beginFrame();
            const bool interpolating = cr::interp::isEnabled();
            const bool turbo = s_turboInput;

            const uint64_t delta = frameStart - lastNs;
            lastNs = frameStart;
            const auto workStart = std::chrono::steady_clock::now();
            const float dtSeconds = std::min(static_cast<float>(static_cast<double>(delta) / 1.0e9), 0.25f);
#if CR_UI_CREACT
            cr::ui::overlay().tick(dtSeconds);
#endif
            cr::mod::tickIdle(dtSeconds);

            const bool running = gameRunning();
            const bool worldFrozen = cr::freecam::freezesWorld();
            cr::vdt::setPaused(running && (pauseMenuOpen() || worldFrozen));
#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
            cr::dev::framecontrol::pollHotkey();
#endif
            if (!running) {
                presentOverlayOnly(platform, frameStart, dtSeconds, gameInitialized);
            }

            if (!gameInitialized) {
                tp_init(argc, argv);
                rainfall::renderer::setVSync(Config::display.vsync.value);
                gameInitialized = true;
            }
            holdGameClock(!running || pauseMenuOpen() || worldFrozen);
#if CR_UI_CREACT
            cr::report::facts::track(running);
#endif

            if (!running) {
                continue;
            }

#if CR_UI_CREACT
            cr::ui::collectModel::release();
#endif

            const float speed = turbo ? Config::display.turbo_speed.value : cr::audio::demoTickScale();

            cr::vdt::setAdaptive(interpolating);
            stepNs = cr::vdt::getStepNs();

            if (interpolating) {
                rPacer.setLimit(Config::display.fps_limit.value);
                const uint64_t step = std::min<uint64_t>(delta, MAX_TICKS_PER_FRAME * stepNs);
                accumulator += static_cast<uint64_t>(static_cast<double>(step) * speed);
            } else {
                rPacer.setFrameNs(stepNs);
                accumulator = stepNs;
            }

            cr::render::tickViewport();
            cr::discord::tick();

            VIWaitForRetrace();
            rainfall::renderer::beginFrame();
            cr::mod::preFrame(dtSeconds);
            cr::freecam::update(dtSeconds);
#if CR_UI_CREACT
            if (cr::freecam::consumeMenuRequest()) {
                cr::ui::overlay().openMenu("/freecam");
            }
#endif

            bool ticked = false;
            for (int steps = 0; accumulator >= stepNs && steps < MAX_TICKS_PER_FRAME; steps++) {
                accumulator -= stepNs;
                cr::render::clearAspectOverride();
                cr::input::Tick();
                tp_tick();
                cr::vdt::commit();
                stepNs = cr::vdt::getStepNs();
                ticked = true;
            }
            if (accumulator >= stepNs) {
                accumulator = 0;
            }

            const float alpha = interpolating ? static_cast<float>(static_cast<double>(accumulator) / static_cast<double>(stepNs)) : 1.0f;
            tp_draw(alpha, ticked);
            cr::mod::postFrame();
            rainfall::renderer::endFrame();

            cr::vdt::reportFrame(delta, workNsSince(workStart));
            rPacer.setSpeed(interpolating ? 1.0f : speed);
            rPacer.endFrame(frameStart);
        }
    }
}

void run(int argc, char *argv[], std::unique_ptr<cr::platform::IPlatform> &platform) {
    const int limit = Config::display.fps_limit.value;
    const bool interpolate = cr::vdt::exceedsNativeRate(limit);
    const bool deltaTime = interpolate && Config::display.delta_time.value;
    cr::vdt::setSimRate(deltaTime ? cr::vdt::simRateForFPS(limit) : 30);
    cr::vdt::setEnabled(deltaTime);
    cr::interp::setEnabled(interpolate);
    cr::core::FramePacer pacer(*platform, interpolate ? limit : 30);
    runFrames(argc, argv, *platform, pacer);

    cr::mod::shutdown();
    cr::settings::save();
#if CR_UI_CREACT
    cr::ui::overlay().close();
#endif
    rainfall::renderer::shutdown();
}

[[noreturn]] void quitStartup() {
#if CR_UI_CREACT
    cr::ui::overlay().close();
#endif
    rainfall::renderer::shutdown();
    std::_Exit(1);
}

void failStartup(cr::platform::IPlatform& platform, const std::string& message) {
    LOG_ERROR("{}", message.c_str());
    platform.ShowSimpleMessageBox(cr::platform::IPlatform::MessageBoxFlags::MSG_ERROR,
                                  "Courage Reborn could not start", message.c_str(), nullptr);
    quitStartup();
}

#if PLATFORM_ANDROID
extern "C" int SDL_main(int argc, char *argv[]);
int SDL_main(int argc, char *argv[]) {

#elif PLATFORM_IOS
int main(int argc, char *argv[]) {
    return SDL_RunApp(argc, argv, ios_main, NULL);
}
static int ios_main(int argc, char *argv[]) {

#else
int main(int argc, char *argv[]) {
#endif

    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

#if CR_UI_CREACT
    if (const std::string reportName = cr::args::crashReportName(argc, argv); !reportName.empty())
        return runCrashReporter(reportName);
#endif
#if CR_UI_CREACT && PC_MOD
    if (cr::modbrowser::forwardLaunchLink(argc, argv))
        return 0;
#endif

    LOG_INFO("Starting Courage Reborn...");

#if defined(DEBUG) && !defined(__SWITCH__)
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
        Config::input.resetDefaults();
        Config::WriteConfig();
    } else {
        Config::ParseConfig();
    }

    if (config.backend.empty()) {
        config.backend = backendName(Config::display.backend.value);
    }

    cr::assets::Readiness readiness = cr::assets::prepare(config.disc_location);
    if (readiness == cr::assets::Readiness::Failed) {
        LOG_ERROR("Asset setup failed.");
        if (!cr::assets::failureReason().empty()) {
            failStartup(*platform, cr::assets::failureReason());
        }
        exit(1);
    }

#ifdef __SWITCH__
    if (readiness == cr::assets::Readiness::NeedsDisc) {
        if (!cr::assets::installWithDialogs(config.disc_location)) {
            LOG_ERROR("Asset setup failed.");
            exit(1);
        }
        readiness = cr::assets::Readiness::Ready;
    }
#endif

    std::string shader_cache = Paths::UserDirFolder(Config::paths.shader_cache).string();
    LOG_INFO("Shader cache: {}", shader_cache);
    rainfall::RendererConfig rfConfig = platform->CreateRainfallConfig(shader_cache, config.backend);
#if CR_UI_CREACT
    cr::ui::overlay().installHooks(rfConfig);
#endif

    rainfall::renderer::setClipDepthRemapEnabled(1);
    if (!rainfall::renderer::init(&rfConfig)) {
        failStartup(*platform, "The renderer failed to start.");
    }
    rainfall::dev::crashHandlerRemove();
    platform->OnWindowCreated();

    rainfall::renderer::setVSync(Config::display.vsync.value);
    rainfall::renderer::setBloomBlur(Config::enhancements.enhanced_bloom.value);
    rainfall::renderer::setMirrorMode(Config::enhancements.mirror_mode.value);
    rainfall::render::setDepthAwareRefraction(true);
#if RAINFALL_DEV_MODE && !CR_UI_CREACT
    rainfall::dev::overlaySetFpsCounterVisible(Config::display.fps_counter.value);
#endif

    cr::rf::initCard();

#if CR_UI_CREACT
    cr::report::facts::start();
    if (!showPendingCrash(*platform)) {
        quitStartup();
    }
#endif

#if CR_UI_CREACT && !PLATFORM_IOS && !PLATFORM_ANDROID
    if (readiness == cr::assets::Readiness::NeedsDisc && Config::game.creact_mode.value == CREACT_FULL) {
        cr::ui::setup::begin();
    }
#endif

#if CR_UI_CREACT
    const int creactMode = Config::game.creact_mode.value;
    if (creactMode == CREACT_DISABLED) {
        cr::ui::themes::configureOverlay();
        cr::ui::enterGame();
    } else if (!cr::ui::themes::openOverlay()) {
        LOG_ERROR("creact overlay failed to open: {}", cr::ui::overlay().error());
        cr::ui::enterGame();
    } else if (creactMode == CREACT_BOOT_SKIP) {
        cr::ui::enterGame();
    } else {
        cr::ui::overlay().setVisible(true);
    }
#endif

    if (readiness == cr::assets::Readiness::NeedsDisc && !installGameData(*platform, config.disc_location)) {
        LOG_ERROR("Asset setup failed.");
        quitStartup();
    }

    std::string gameData = Paths::UserDirFolder(Config::paths.game_folder).string();
    DVDSetRoot(gameData.c_str());

    if (!cr::game::Init(gameData)) {
        failStartup(*platform, "Could not determine which version of the game is installed in\n" + gameData);
    }

    cr::game::ApplyLanguage();
    cr::audio::applyChannels();
    cr::audio::applyReverb();

    if (!cr::dol::init(gameData.c_str())) {
        failStartup(*platform, "Loading main.dol from the game data failed.");
    }

    const std::string unusableFile = cr::assets::findUnusableBootFile();
    if (!unusableFile.empty()) {
        failStartup(*platform, "The game file\n" + unusableFile +
                                   "\nis missing, damaged or was changed.\n\nInstalled game data:\n" + gameData +
                                   "\n\nRemove that folder and start again to set the game up from your disc.");
    }

    cr::input::Initialize();
    cr::discord::init();
    cr::mod::init();

    cr::texpack::init();
#if CR_UI_CREACT
    cr::updater::start();
#endif
#if CR_UI_CREACT && PC_MOD
    cr::modbrowser::start(config.link);
#endif
    cr::patching::initBloPatches();
    cr::dev::savestates::loadFromDisk();
#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)
    cr::dev::framecontrol::loadFromDisk();
#endif
    cr::render::init();

    runStaticInit();
    run(argc, argv, platform);

#if CR_UI_CREACT
    cr::report::shutdown();
    cr::report::facts::stop();
    cr::updater::shutdown();
#endif
#if CR_UI_CREACT && PC_MOD
    cr::modbrowser::shutdown();
#endif
    cr::discord::shutdown();
    cr::texpack::shutdown();

    platform->Shutdown();

    return 0;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    return main(__argc, __argv);
}
#endif
