#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <string>
#include <filesystem>

#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>

#include "cr/core/config/config.hpp"
#include "cr/core/paths.hpp"
#include "cr/cr.hpp"

#include "cr/utility/log.hpp"

CR_FILENAME_LOGGER();

#define LOG_RING_SIZE 256
#define LOG_LINE_LEN  256

static char s_logRing[LOG_RING_SIZE][LOG_LINE_LEN];
static int  s_logRingPos   = 0;
static int  s_logRingCount = 0;
static bool s_logLockInit  = false;

static void writeLogRing(FILE* log) {
    fprintf(log, "\nConsole Output (last %d lines):\n", s_logRingCount);
    int start = (s_logRingCount < LOG_RING_SIZE) ? 0 : s_logRingPos;
    for (int i = 0; i < s_logRingCount; i++) {
        int idx = (start + i) % LOG_RING_SIZE;
        if (s_logRing[idx][0])
            fprintf(log, "  %s\n", s_logRing[idx]);
    }
}

static void writeGameState(FILE* log) {
    fprintf(log, "\nGame State:\n");
    const char* gpuDriver = SDL_GetHint(SDL_HINT_GPU_DRIVER);
    if (gpuDriver) fprintf(log, "  GPU Driver: %s\n", gpuDriver);

    fprintf(log, "  SDL Version: %d.%d.%d\n",
            SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
}

#ifdef _WIN32
static wchar_t s_cfgPathW[512] = {};
#endif

static std::string crashDumpDirectory() {
    namespace fs = std::filesystem;
    fs::path dumpDir = Paths::UserDirFolder(Config::paths.crash_dumps);
    Paths::EnsureDirectory(dumpDir);
    return dumpDir.string();
}

static std::string configPath() {
    namespace fs = std::filesystem;
    static const fs::path configPath = []() {
        fs::path launch = fs::path(Paths::GetLaunchDir() + CONFIG_FILENAME);
        std::error_code ec;
        if (fs::exists(launch, ec)) {
            return launch;
        }
        return fs::path(Paths::GetWriteDir() + CONFIG_FILENAME);
    }();
    return configPath.string();
}

static void WriteConfig(FILE* log) {
#ifdef _WIN32
    FILE* cfg = s_cfgPathW[0] ? _wfopen(s_cfgPathW, L"r") : nullptr;
#else
    std::string cfgPathStr = configPath();
    FILE* cfg = fopen(cfgPathStr.c_str(), "r");
#endif
    if (!cfg) {
        fprintf(log, "\nConfig: (no config.ini found)\n");
        return;
    }
    fprintf(log, "\nConfig (config.ini):\n");
    char line[512];
    while (fgets(line, sizeof(line), cfg)) {
        char* nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        fprintf(log, "  %s\n", line);
    }
    fclose(cfg);
}

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <stdarg.h>

#pragma comment(lib, "dbghelp.lib")

static CRITICAL_SECTION s_logLock;
static FILE*   s_origStdout   = NULL;
static int     s_pipeRead     = -1;
static int     s_pipeWrite    = -1;
static HANDLE  s_captureThread = NULL;
static char    s_crashDumpDir[512] = "";
static wchar_t s_crashDumpDirW[512] = {};

void cr::debug::crashLogCapture(const char* line) {
    if (!s_logLockInit) return;
    EnterCriticalSection(&s_logLock);
    strncpy(s_logRing[s_logRingPos], line, LOG_LINE_LEN - 1);
    s_logRing[s_logRingPos][LOG_LINE_LEN - 1] = '\0';
    char* nl = strchr(s_logRing[s_logRingPos], '\n');
    if (nl) *nl = '\0';
    s_logRingPos = (s_logRingPos + 1) % LOG_RING_SIZE;
    if (s_logRingCount < LOG_RING_SIZE) s_logRingCount++;
    LeaveCriticalSection(&s_logLock);
}

static const char* ExceptionCodeToString(DWORD code) {
    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION:      return "ACCESS_VIOLATION";
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "ARRAY_BOUNDS_EXCEEDED";
        case EXCEPTION_STACK_OVERFLOW:        return "STACK_OVERFLOW";
        case EXCEPTION_ILLEGAL_INSTRUCTION:   return "ILLEGAL_INSTRUCTION";
        case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "INT_DIVIDE_BY_ZERO";
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:    return "FLT_DIVIDE_BY_ZERO";
        default:                              return "UNKNOWN";
    }
}

static void WriteSystemInfo(FILE* log) {
    fprintf(log, "\nSystem:\n");

    MEMORYSTATUSEX mem = {};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        fprintf(log, "  RAM: %llu MB total, %llu MB available\n",
                mem.ullTotalPhys / (1024*1024), mem.ullAvailPhys / (1024*1024));
    }

    OSVERSIONINFOEXA osvi = {};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    fprintf(log, "  OS: Windows %d.%d build %d\n",
            osvi.dwMajorVersion, osvi.dwMinorVersion, osvi.dwBuildNumber);

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    fprintf(log, "  Processors: %u\n", si.dwNumberOfProcessors);
    fprintf(log, "  Architecture: %s\n",
            si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? "x64" :
            si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_INTEL ? "x86" : "other");
}

static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep) {
    wchar_t wLogPath[600];
    wchar_t wDmpPath[600];
    const wchar_t* base = s_crashDumpDirW[0] ? s_crashDumpDirW : L".";

    time_t now = time(NULL);
    struct tm t;
    localtime_s(&t, &now);

    _snwprintf_s(wLogPath, _countof(wLogPath), _TRUNCATE,
                 L"%s\\crash_%04d%02d%02d_%02d%02d%02d.txt",
                 base, t.tm_year+1900, t.tm_mon+1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    _snwprintf_s(wDmpPath, _countof(wDmpPath), _TRUNCATE,
                 L"%s\\crash_%04d%02d%02d_%02d%02d%02d.dmp",
                 base, t.tm_year+1900, t.tm_mon+1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);

    char logPath[600];
    WideCharToMultiByte(CP_UTF8, 0, wLogPath, -1, logPath, sizeof(logPath), nullptr, nullptr);
    char dmpPath[600];
    WideCharToMultiByte(CP_UTF8, 0, wDmpPath, -1, dmpPath, sizeof(dmpPath), nullptr, nullptr);

    HANDLE dmpFile = CreateFileW(wDmpPath, GENERIC_WRITE, 0, NULL,
                                 CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (dmpFile != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mei;
        mei.ThreadId          = GetCurrentThreadId();
        mei.ExceptionPointers = ep;
        mei.ClientPointers    = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dmpFile,
                          MiniDumpWithDataSegs, &mei, NULL, NULL);
        CloseHandle(dmpFile);
    }

    FILE* log = _wfopen(wLogPath, L"w");
    if (log) {
        fprintf(log, "=== CRASH REPORT ===\n");
        fprintf(log, "Version: %s\n", APP_VERSION);
        fprintf(log, "Build:   %s %s\n", __DATE__, __TIME__);

        char timeBuf[64];
        ctime_s(timeBuf, sizeof(timeBuf), &now);
        fprintf(log, "Time:    %s", timeBuf);
        fprintf(log, "==========================================\n");

        DWORD code = ep->ExceptionRecord->ExceptionCode;
        fprintf(log, "\nException: 0x%08X (%s)\n", code, ExceptionCodeToString(code));
        fprintf(log, "Address:   %p\n", ep->ExceptionRecord->ExceptionAddress);

        if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2) {
            const char* op = ep->ExceptionRecord->ExceptionInformation[0] == 0 ? "reading" : "writing";
            fprintf(log, "Fault:     %s address 0x%016llX\n", op,
                    (unsigned long long)ep->ExceptionRecord->ExceptionInformation[1]);
        }

        CONTEXT* ctx = ep->ContextRecord;
        fprintf(log, "\nRegisters:\n");
#if defined(_M_X64) || defined(_WIN64)
        fprintf(log, "  RAX=%016llX  RBX=%016llX  RCX=%016llX  RDX=%016llX\n",
                (unsigned long long)ctx->Rax, (unsigned long long)ctx->Rbx,
                (unsigned long long)ctx->Rcx, (unsigned long long)ctx->Rdx);
        fprintf(log, "  RSI=%016llX  RDI=%016llX  RBP=%016llX  RSP=%016llX\n",
                (unsigned long long)ctx->Rsi, (unsigned long long)ctx->Rdi,
                (unsigned long long)ctx->Rbp, (unsigned long long)ctx->Rsp);
        fprintf(log, "  R8 =%016llX  R9 =%016llX  R10=%016llX  R11=%016llX\n",
                (unsigned long long)ctx->R8,  (unsigned long long)ctx->R9,
                (unsigned long long)ctx->R10, (unsigned long long)ctx->R11);
        fprintf(log, "  R12=%016llX  R13=%016llX  R14=%016llX  R15=%016llX\n",
                (unsigned long long)ctx->R12, (unsigned long long)ctx->R13,
                (unsigned long long)ctx->R14, (unsigned long long)ctx->R15);
        fprintf(log, "  RIP=%016llX  EFLAGS=%08X\n",
                (unsigned long long)ctx->Rip, (unsigned)ctx->EFlags);
#else
        fprintf(log, "  EAX=%08X  EBX=%08X  ECX=%08X  EDX=%08X\n",
                ctx->Eax, ctx->Ebx, ctx->Ecx, ctx->Edx);
        fprintf(log, "  ESI=%08X  EDI=%08X  EBP=%08X  ESP=%08X\n",
                ctx->Esi, ctx->Edi, ctx->Ebp, ctx->Esp);
        fprintf(log, "  EIP=%08X  EFLAGS=%08X\n", ctx->Eip, ctx->EFlags);
#endif

        fprintf(log, "\nStack Trace:\n");
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        HANDLE proc = GetCurrentProcess();
        SymInitialize(proc, NULL, TRUE);

        STACKFRAME64 frame = {};
#if defined(_M_X64) || defined(_WIN64)
        frame.AddrPC.Offset    = ctx->Rip;    frame.AddrPC.Mode    = AddrModeFlat;
        frame.AddrFrame.Offset = ctx->Rbp;    frame.AddrFrame.Mode = AddrModeFlat;
        frame.AddrStack.Offset = ctx->Rsp;    frame.AddrStack.Mode = AddrModeFlat;
        const DWORD machineType = IMAGE_FILE_MACHINE_AMD64;
#else
        frame.AddrPC.Offset    = ctx->Eip;    frame.AddrPC.Mode    = AddrModeFlat;
        frame.AddrFrame.Offset = ctx->Ebp;    frame.AddrFrame.Mode = AddrModeFlat;
        frame.AddrStack.Offset = ctx->Esp;    frame.AddrStack.Mode = AddrModeFlat;
        const DWORD machineType = IMAGE_FILE_MACHINE_I386;
#endif

        char symBuf[sizeof(SYMBOL_INFO) + 256];
        SYMBOL_INFO* sym = (SYMBOL_INFO*)symBuf;
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen   = 255;

        IMAGEHLP_LINE64 srcLine = {};
        srcLine.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

        for (int i = 0; i < 64; i++) {
            if (!StackWalk64(machineType, proc, GetCurrentThread(),
                             &frame, ctx, NULL,
                             SymFunctionTableAccess64, SymGetModuleBase64, NULL))
                break;
            if (frame.AddrPC.Offset == 0) break;

            DWORD64 addr   = frame.AddrPC.Offset;
            DWORD   disp   = 0;
            DWORD64 disp64 = 0;
            fprintf(log, "  [%02d] 0x%016llX", i, (unsigned long long)addr);
            if (SymFromAddr(proc, addr, &disp64, sym))
                fprintf(log, "  %s+0x%X", sym->Name, (unsigned)disp64);
            if (SymGetLineFromAddr64(proc, addr, &disp, &srcLine))
                fprintf(log, "  (%s:%d)", srcLine.FileName, srcLine.LineNumber);
            fprintf(log, "\n");
        }
        SymCleanup(proc);

        fprintf(log, "\nStack Memory (SP, 256 bytes):\n ");
#if defined(_M_X64) || defined(_WIN64)
        unsigned char* sp = (unsigned char*)(uintptr_t)ctx->Rsp;
#else
        unsigned char* sp = (unsigned char*)(uintptr_t)ctx->Esp;
#endif
        for (int i = 0; i < 256; i++) {
            if (!IsBadReadPtr(sp + i, 1))
                fprintf(log, " %02X", sp[i]);
            else
                fprintf(log, " ??");
            if ((i + 1) % 16 == 0 && i < 255) fprintf(log, "\n ");
        }
        fprintf(log, "\n");

        writeGameState(log);
        WriteConfig(log);
        WriteSystemInfo(log);
        writeLogRing(log);

        fprintf(log, "\n=== END CRASH REPORT ===\n");
        fclose(log);
    }

    char msg[1024];
    snprintf(msg, sizeof(msg),
             "The game has crashed.\n\n"
             "Exception: 0x%08X (%s)\n"
             "Address: %p\n\n"
             "Crash log: %s\n"
             "Minidump: %s\n\n"
             "Please share the crash log when reporting.",
             ep->ExceptionRecord->ExceptionCode,
             ExceptionCodeToString(ep->ExceptionRecord->ExceptionCode),
             ep->ExceptionRecord->ExceptionAddress,
             logPath, dmpPath);

    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MegaParty - Crash", msg, NULL);
    return EXCEPTION_EXECUTE_HANDLER;
}

void cr::debug::installCrashHandler() {
    std::string dir = crashDumpDirectory();
    snprintf(s_crashDumpDir, sizeof(s_crashDumpDir), "%s", dir.c_str());
    MultiByteToWideChar(CP_UTF8, 0, s_crashDumpDir, -1, s_crashDumpDirW, _countof(s_crashDumpDirW));

    std::string cfgUtf8 = configPath();
    MultiByteToWideChar(CP_UTF8, 0, cfgUtf8.c_str(), -1, s_cfgPathW, _countof(s_cfgPathW));

    InitializeCriticalSection(&s_logLock);
    s_logLockInit = true;
    SetUnhandledExceptionFilter(CrashHandler);
    LOG_INFO("handler armed (dumps -> {})\n", s_crashDumpDir);
}

#else

#include <signal.h>
#include <execinfo.h>
#include <pthread.h>
#include <sys/utsname.h>
#include <unistd.h>
#include <stdlib.h>

#ifdef __APPLE__
// on macOS no _XOPEN_SOURCE gate
// avoiding conflicts with the BSD types (u_int, u_char, u_short) that
// sys/sysctl.h pulls in via sys/ucred.h and sys/proc.h.
#include <sys/ucontext.h>
#include <sys/sysctl.h>
#else // Linux / generic POSIX
// Linux's ucontext.h requires _XOPEN_SOURCE; define it only for this TU.
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#include <ucontext.h>
#ifdef __linux__
#include <sys/sysinfo.h>
#endif
#endif // platform

static pthread_mutex_t s_logLock = PTHREAD_MUTEX_INITIALIZER;

static char s_altStack[65536];

void cr::debug::crashLogCapture(const char* line) {
    if (!s_logLockInit) return;
    pthread_mutex_lock(&s_logLock);
    strncpy(s_logRing[s_logRingPos], line, LOG_LINE_LEN - 1);
    s_logRing[s_logRingPos][LOG_LINE_LEN - 1] = '\0';
    char* nl = strchr(s_logRing[s_logRingPos], '\n');
    if (nl) *nl = '\0';
    s_logRingPos = (s_logRingPos + 1) % LOG_RING_SIZE;
    if (s_logRingCount < LOG_RING_SIZE) s_logRingCount++;
    pthread_mutex_unlock(&s_logLock);
}

static const char* SignalToString(int sig) {
    switch (sig) {
        case SIGSEGV: return "SIGSEGV (Segmentation Fault)";
        case SIGABRT: return "SIGABRT (Abort)";
        case SIGFPE:  return "SIGFPE (Floating Point Exception)";
        case SIGILL:  return "SIGILL (Illegal Instruction)";
        case SIGBUS:  return "SIGBUS (Bus Error)";
        default:      return "UNKNOWN";
    }
}

static void WriteSystemInfo(FILE* log) {
    fprintf(log, "\nSystem:\n");

    struct utsname uts;
    if (uname(&uts) == 0)
        fprintf(log, "  OS: %s %s %s\n", uts.sysname, uts.release, uts.machine);

#ifdef __linux__
    struct sysinfo si;
    if (sysinfo(&si) == 0) {
        unsigned long long total = (unsigned long long)si.totalram * si.mem_unit / (1024*1024);
        unsigned long long free_ = (unsigned long long)si.freeram  * si.mem_unit / (1024*1024);
        fprintf(log, "  RAM: %llu MB total, %llu MB available\n", total, free_);
    }
#endif
#ifdef __APPLE__
    {
        int64_t memBytes = 0;
        size_t  len      = sizeof(memBytes);
        if (sysctlbyname("hw.memsize", &memBytes, &len, NULL, 0) == 0)
            fprintf(log, "  RAM: %lld MB total\n", memBytes / (1024*1024));
    }
#endif

#ifdef __APPLE__
    {
        // _SC_NPROCESSORS_ONLN is hidden on macOS without Darwin extensions;
        // query hw.logicalcpu via sysctl instead.
        int32_t ncpu = 0;
        size_t  ncpuLen = sizeof(ncpu);
        if (sysctlbyname("hw.logicalcpu", &ncpu, &ncpuLen, NULL, 0) == 0 && ncpu > 0)
            fprintf(log, "  Processors: %d\n", ncpu);
    }
#else
    {
        long nprocs = sysconf(_SC_NPROCESSORS_ONLN);
        if (nprocs > 0)
            fprintf(log, "  Processors: %ld\n", nprocs);
    }
#endif
}

static void WriteRegisters(FILE* log, void* ctx) {
    if (!ctx) return;
    ucontext_t* uc = (ucontext_t*)ctx;

#if defined(__linux__) && defined(__x86_64__)
    mcontext_t* mc = &uc->uc_mcontext;
    fprintf(log, "\nRegisters:\n");
    fprintf(log, "  RAX=%016llX  RBX=%016llX  RCX=%016llX  RDX=%016llX\n",
            (unsigned long long)mc->gregs[REG_RAX], (unsigned long long)mc->gregs[REG_RBX],
            (unsigned long long)mc->gregs[REG_RCX], (unsigned long long)mc->gregs[REG_RDX]);
    fprintf(log, "  RSI=%016llX  RDI=%016llX  RBP=%016llX  RSP=%016llX\n",
            (unsigned long long)mc->gregs[REG_RSI], (unsigned long long)mc->gregs[REG_RDI],
            (unsigned long long)mc->gregs[REG_RBP], (unsigned long long)mc->gregs[REG_RSP]);
    fprintf(log, "  R8 =%016llX  R9 =%016llX  R10=%016llX  R11=%016llX\n",
            (unsigned long long)mc->gregs[REG_R8],  (unsigned long long)mc->gregs[REG_R9],
            (unsigned long long)mc->gregs[REG_R10], (unsigned long long)mc->gregs[REG_R11]);
    fprintf(log, "  R12=%016llX  R13=%016llX  R14=%016llX  R15=%016llX\n",
            (unsigned long long)mc->gregs[REG_R12], (unsigned long long)mc->gregs[REG_R13],
            (unsigned long long)mc->gregs[REG_R14], (unsigned long long)mc->gregs[REG_R15]);
    fprintf(log, "  RIP=%016llX  EFLAGS=%08llX\n",
            (unsigned long long)mc->gregs[REG_RIP], (unsigned long long)mc->gregs[REG_EFL]);

#elif defined(__linux__) && defined(__i386__)
    mcontext_t* mc = &uc->uc_mcontext;
    fprintf(log, "\nRegisters:\n");
    fprintf(log, "  EAX=%08lX  EBX=%08lX  ECX=%08lX  EDX=%08lX\n",
            (unsigned long)mc->gregs[REG_EAX], (unsigned long)mc->gregs[REG_EBX],
            (unsigned long)mc->gregs[REG_ECX], (unsigned long)mc->gregs[REG_EDX]);
    fprintf(log, "  ESI=%08lX  EDI=%08lX  EBP=%08lX  ESP=%08lX\n",
            (unsigned long)mc->gregs[REG_ESI], (unsigned long)mc->gregs[REG_EDI],
            (unsigned long)mc->gregs[REG_EBP], (unsigned long)mc->gregs[REG_ESP]);
    fprintf(log, "  EIP=%08lX  EFLAGS=%08lX\n",
            (unsigned long)mc->gregs[REG_EIP], (unsigned long)mc->gregs[REG_EFL]);

#elif defined(__APPLE__) && defined(__x86_64__)
    fprintf(log, "\nRegisters:\n");
    fprintf(log, "  RAX=%016llX  RBX=%016llX  RCX=%016llX  RDX=%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__rax,
            (unsigned long long)uc->uc_mcontext->__ss.__rbx,
            (unsigned long long)uc->uc_mcontext->__ss.__rcx,
            (unsigned long long)uc->uc_mcontext->__ss.__rdx);
    fprintf(log, "  RSI=%016llX  RDI=%016llX  RBP=%016llX  RSP=%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__rsi,
            (unsigned long long)uc->uc_mcontext->__ss.__rdi,
            (unsigned long long)uc->uc_mcontext->__ss.__rbp,
            (unsigned long long)uc->uc_mcontext->__ss.__rsp);
    fprintf(log, "  R8 =%016llX  R9 =%016llX  R10=%016llX  R11=%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__r8,
            (unsigned long long)uc->uc_mcontext->__ss.__r9,
            (unsigned long long)uc->uc_mcontext->__ss.__r10,
            (unsigned long long)uc->uc_mcontext->__ss.__r11);
    fprintf(log, "  R12=%016llX  R13=%016llX  R14=%016llX  R15=%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__r12,
            (unsigned long long)uc->uc_mcontext->__ss.__r13,
            (unsigned long long)uc->uc_mcontext->__ss.__r14,
            (unsigned long long)uc->uc_mcontext->__ss.__r15);
    fprintf(log, "  RIP=%016llX  RFLAGS=%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__rip,
            (unsigned long long)uc->uc_mcontext->__ss.__rflags);

#elif defined(__APPLE__) && defined(__arm64__)
    fprintf(log, "\nRegisters:\n");
    for (int i = 0; i < 29; i++)
        fprintf(log, "  x%-2d=%016llX\n", i, (unsigned long long)uc->uc_mcontext->__ss.__x[i]);
    fprintf(log, "  fp =%016llX  lr =%016llX\n",
            (unsigned long long)uc->uc_mcontext->__ss.__fp,
            (unsigned long long)uc->uc_mcontext->__ss.__lr);
    fprintf(log, "  sp =%016llX  pc =%016llX  cpsr=%08X\n",
            (unsigned long long)uc->uc_mcontext->__ss.__sp,
            (unsigned long long)uc->uc_mcontext->__ss.__pc,
            (unsigned)uc->uc_mcontext->__ss.__cpsr);
#else
    (void)log; (void)uc;
#endif
}

static char s_crashDumpDir[512] = "";
static pthread_t s_mainThread;

static void CrashHandlerPosix(int sig, siginfo_t* info, void* ctx) {
    char logPath[600];

    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);

    snprintf(logPath, sizeof(logPath), "%s/crash_%04d%02d%02d_%02d%02d%02d.txt",
            s_crashDumpDir, t.tm_year+1900, t.tm_mon+1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);

    FILE* log = fopen(logPath, "w");
    if (log) {
        fprintf(log, "=== CRASH REPORT ===\n");
        fprintf(log, "Version: %s\n", APP_VERSION);
        fprintf(log, "Build:   %s %s\n", __DATE__, __TIME__);

        char timeBuf[64];
        ctime_r(&now, timeBuf);
        fprintf(log, "Time:    %s", timeBuf);
        fprintf(log, "==========================================\n");

        fprintf(log, "\nSignal: %d (%s)\n", sig, SignalToString(sig));
        if (info)
            fprintf(log, "Fault Address: %p\n", info->si_addr);

        WriteRegisters(log, ctx);

        fprintf(log, "\nStack Trace:\n");
        void* frames[64];
        int   nframes = backtrace(frames, 64);
        char** syms   = backtrace_symbols(frames, nframes);
        if (syms) {
            for (int i = 0; i < nframes; i++)
                fprintf(log, "  [%02d] %s\n", i, syms[i]);
            free(syms);
        }

        writeGameState(log);
        WriteConfig(log);
        WriteSystemInfo(log);
        writeLogRing(log);

        fprintf(log, "\n=== END CRASH REPORT ===\n");
        fclose(log);
    }

    char msg[1024];
    snprintf(msg, sizeof(msg),
             "The game has crashed.\n\n"
             "Signal: %d (%s)\n\n"
             "Crash log: %s\n\n"
             "Please share the crash log when reporting.",
             sig, SignalToString(sig), logPath);

    if (pthread_equal(pthread_self(), s_mainThread)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MegaParty - Crash", msg, NULL);
    } else {
        fprintf(stderr, "%s\n", msg);
    }

    signal(sig, SIG_DFL);
    raise(sig);
}

void cr::debug::installCrashHandler() {
    s_mainThread = pthread_self();
    std::string dir = crashDumpDirectory();
    snprintf(s_crashDumpDir, sizeof(s_crashDumpDir), "%s", dir.c_str());

    s_logLockInit = true;

    stack_t ss = {};
    ss.ss_sp    = s_altStack;
    ss.ss_size  = sizeof(s_altStack);
    ss.ss_flags = 0;
    sigaltstack(&ss, NULL);

    struct sigaction sa = {};
    sa.sa_sigaction = CrashHandlerPosix;
    sa.sa_flags     = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    sigaction(SIGFPE,  &sa, NULL);
    sigaction(SIGILL,  &sa, NULL);
    sigaction(SIGBUS,  &sa, NULL);
    LOG_INFO("handler armed (dumps -> {})\n", s_crashDumpDir);
}

#endif
