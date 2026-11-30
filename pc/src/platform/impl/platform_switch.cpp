#include "cr/platform/impl/platform_switch.hpp"

#include "cr/platform/common/crash_handler.hpp"
#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/core/paths.hpp"
#include "cr/utility/log.hpp"

#include <rainfall/platform.h>

extern "C" {
#include <switch/result.h>
#include <switch/kernel/svc.h>
#include <switch/arm/thread_context.h>
#include <switch/services/applet.h>
#include <switch/applets/error.h>
}

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <malloc.h>
#include <sys/stat.h>

CR_FILENAME_LOGGER();

alignas(16) u8 __nx_exception_stack[0x4000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr int kMaxBacktraceFrames = 32;

char sCrashDumpDir[512] = "";

struct StackFrame {
    StackFrame* mPrevious;
    uintptr_t mReturnAddress;
};

const char* exceptionName(u32 description) {
    switch (description) {
        case ThreadExceptionDesc_InstructionAbort: return "InstructionAbort";
        case ThreadExceptionDesc_MisalignedPC:     return "MisalignedPC";
        case ThreadExceptionDesc_MisalignedSP:     return "MisalignedSP";
        case ThreadExceptionDesc_SError:           return "SError";
        case ThreadExceptionDesc_BadSVC:           return "BadSVC";
        case ThreadExceptionDesc_Trap:             return "Trap";
        case ThreadExceptionDesc_Other:            return "Other";
        default:                                   return "Unknown";
    }
}

uintptr_t findImageBase(uintptr_t address) {
    MemoryInfo memory = {};
    u32 pageInfo = 0;
    if (R_FAILED(svcQueryMemory(&memory, &pageInfo, address))) {
        return 0;
    }
    return static_cast<uintptr_t>(memory.addr);
}

bool isReadableFrame(const StackFrame* frame) {
    const uintptr_t address = reinterpret_cast<uintptr_t>(frame);
    if (address < 0x1000 || (address % alignof(StackFrame)) != 0) {
        return false;
    }

    MemoryInfo memory = {};
    u32 pageInfo = 0;
    if (R_FAILED(svcQueryMemory(&memory, &pageInfo, address))) {
        return false;
    }
    return (memory.perm & Perm_R) != 0 &&
           address + sizeof(StackFrame) <= memory.addr + memory.size;
}

void writeRegisters(FILE* log, const ThreadExceptionDump* dump) {
    fprintf(log, "\nRegisters:\n");
    for (int index = 0; index < 29; index++) {
        fprintf(log, "  X%-2d=%016llX%s", index,
                static_cast<unsigned long long>(dump->cpu_gprs[index].x),
                (index % 4 == 3) ? "\n" : "");
    }
    fprintf(log, "\n  FP =%016llX  LR =%016llX  SP =%016llX  PC =%016llX\n",
            static_cast<unsigned long long>(dump->fp.x),
            static_cast<unsigned long long>(dump->lr.x),
            static_cast<unsigned long long>(dump->sp.x),
            static_cast<unsigned long long>(dump->pc.x));
    fprintf(log, "  PSTATE=%08X  ESR=%08X  FAR=%016llX\n",
            dump->pstate, dump->esr, static_cast<unsigned long long>(dump->far.x));
}

void writeBacktrace(FILE* log, const ThreadExceptionDump* dump, uintptr_t imageBase) {
    fprintf(log, "\nStack Trace (offsets into CourageReborn.elf):\n");
    fprintf(log, "  [00] 0x%llX\n", static_cast<unsigned long long>(dump->pc.x - imageBase));
    fprintf(log, "  [01] 0x%llX\n", static_cast<unsigned long long>(dump->lr.x - imageBase));

    const StackFrame* frame = reinterpret_cast<const StackFrame*>(dump->fp.x);
    for (int index = 2; index < kMaxBacktraceFrames && isReadableFrame(frame); index++) {
        fprintf(log, "  [%02d] 0x%llX\n", index,
                static_cast<unsigned long long>(frame->mReturnAddress - imageBase));
        if (frame->mPrevious <= frame) {
            break;
        }
        frame = frame->mPrevious;
    }
}

}

extern "C" int posix_memalign(void** outMemory, size_t alignment, size_t size) {
    void* memory = memalign(alignment, size);
    if (!memory) {
        return ENOMEM;
    }
    *outMemory = memory;
    return 0;
}

extern "C" void __libnx_exception_handler(ThreadExceptionDump* dump) {
    time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);

    char logPath[600];
    snprintf(logPath, sizeof(logPath), "%s/crash_%04d%02d%02d_%02d%02d%02d.txt",
             sCrashDumpDir,
             local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
             local.tm_hour, local.tm_min, local.tm_sec);

    FILE* log = fopen(logPath, "w");
    if (!log) {
        return;
    }

    const uintptr_t imageBase = findImageBase(static_cast<uintptr_t>(dump->pc.x));

    fprintf(log, "=== CRASH REPORT ===\n");
    fprintf(log, "Version: %s\n", APP_VERSION);
    fprintf(log, "Build:   %s %s\n", __DATE__, __TIME__);
    fprintf(log, "==========================================\n");
    fprintf(log, "\nException: 0x%08X (%s)\n", dump->error_desc, exceptionName(dump->error_desc));
    fprintf(log, "Fault Address: 0x%016llX\n", static_cast<unsigned long long>(dump->far.x));
    fprintf(log, "Image Base: 0x%016llX\n", static_cast<unsigned long long>(imageBase));

    writeRegisters(log, dump);
    writeBacktrace(log, dump, imageBase);
    cr::platform::common::crash_handler::WriteLogRing(log);

    fprintf(log, "\n=== END CRASH REPORT ===\n");
    fclose(log);
}

namespace cr::platform::impl {

    bool PlatformSwitch::Initialize() {
        rainfall::platform::setDataDir("/switch/tpnx/");
        std::string appDir = Paths::GetWriteDir();
        if (!appDir.empty() && appDir.back() == '/') {
            appDir.pop_back();
        }
        mkdir(appDir.c_str(), 0777);

        const std::string logPath = appDir + "/log.txt";
        if (std::freopen(logPath.c_str(), "w", stderr)) {
            std::setvbuf(stderr, nullptr, _IONBF, 0);
        }

        InstallCrashHandler();
        return true;
    }

    void PlatformSwitch::Shutdown() {
        std::_Exit(0);
    }

    std::string PlatformSwitch::GetName() const {
        return "Nintendo Switch (deko3d)";
    }

    rainfall::RendererConfig PlatformSwitch::CreateRainfallConfig(std::string& cacheDir, std::string& backend) {
        (void)backend;

        rainfall::RendererConfig config;
        memset(&config, 0, sizeof(config));
        config.shaderCacheDir = cacheDir.c_str();
        config.gameWidth      = 608;
        config.gameHeight     = 448;
        config.windowWidth    = kWindowWidth;
        config.windowHeight   = kWindowHeight;
        config.renderScale    = ClampRenderScale(static_cast<float>(Config::display.render_scale));
        config.windowMode     = rainfall::WindowMode::Fullscreen;
        config.windowTitle    = APP_NAME;
        config.backendChoice  = rainfall::backend::Choice::Deko3d;

        config.getClearColor  = [](float* red, float* green, float* blue, float* alpha) {
            *red = 0.0f;
            *green = 0.0f;
            *blue = 0.0f;
            *alpha = 1.0f;
        };

        config.onEvent = cr::input::ProcessEvent;
        return config;
    }

    uint64_t PlatformSwitch::GetTickNS() {
        return rainfall::platform::getTicksNS();
    }

    void PlatformSwitch::DelayNS(uint64_t ns) {
        rainfall::platform::delayNS(ns);
    }

    uint64_t PlatformSwitch::GetTicks() {
        return rainfall::platform::getTicks();
    }

    void PlatformSwitch::Delay(uint32_t ms) {
        rainfall::platform::delayNS(static_cast<uint64_t>(ms) * 1000000ull);
    }

    void PlatformSwitch::PumpEvents() {
        appletMainLoop();
    }

    bool PlatformSwitch::InitVideo() {
        return true;
    }

    const char* PlatformSwitch::GetDefaultGpuDriver() const {
        return nullptr;
    }

    bool PlatformSwitch::SupportsProcessRelaunch() const {
        return false;
    }

    bool PlatformSwitch::SupportsOpenGLBackend() const {
        return false;
    }

    float PlatformSwitch::MinRenderScale() const {
        return 0.25f;
    }

    float PlatformSwitch::MaxRenderScale() const {
        return 2.0f;
    }

    size_t PlatformSwitch::GetMemoryFootprint() const {
        u64 usedBytes = 0;
        if (R_FAILED(svcGetInfo(&usedBytes, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0))) {
            return 0;
        }
        return static_cast<size_t>(usedBytes);
    }

    bool PlatformSwitch::ShowSimpleMessageBox(MessageBoxFlags flags, const char* title, const char* message, void* window) {
        (void)window;

        if (flags != MessageBoxFlags::MSG_ERROR) {
            LOG_INFO("{}: {}", title, message);
            return true;
        }

        LOG_ERROR("{}: {}", title, message);

        ErrorApplicationConfig dialog;
        errorApplicationCreate(&dialog, title, message);
        return R_SUCCEEDED(errorApplicationShow(&dialog));
    }

    void PlatformSwitch::InstallCrashHandler() {
        std::string dir = cr::platform::common::crash_handler::GetCrashDumpDirectory();
        snprintf(sCrashDumpDir, sizeof(sCrashDumpDir), "%s", dir.c_str());
        cr::platform::common::crash_handler::sLogLockInit = true;
        LOG_INFO("Crash handler armed (dumps -> {})", sCrashDumpDir);
    }
}
