#include "cr/platform/common/signal_crash.hpp"

#include "cr/platform/common/crash_handler.hpp"
#include "cr/platform/common/output.hpp"
#include "cr/platform/common/privacy.hpp"
#include "cr/platform/common/process.hpp"
#include "cr/platform/common/system_facts.hpp"
#include "cr/utility/log.hpp"
#include "cr/utility/log_ring.hpp"

#include <atomic>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <execinfo.h>
#include <mach-o/dyld.h>
#include <sys/ucontext.h>
#else
#include <ucontext.h>
#include <unwind.h>
#endif

CR_FILENAME_LOGGER();

namespace cr::platform::common::signal_crash {
    namespace {
        constexpr int kSignals[] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS, SIGTRAP};
        constexpr int kSignalCount = sizeof(kSignals) / sizeof(kSignals[0]);
        constexpr int kMaxFrames = 64;
        constexpr long kLogDrainNanoseconds = 50'000'000;

        alignas(16) char sAlternateStack[128 * 1024];
        struct sigaction sPrevious[kSignalCount];
        std::atomic_flag sCrashing = ATOMIC_FLAG_INIT;
        pthread_t sCrashedThread;

        char sFolder[1024];
        char sReportName[64];
        char sPath[1280];
        std::uintptr_t sGameBase = 0;
        void *sFrames[kMaxFrames];

        struct Description {
            const char *name;
            const char *summary;
        };

        Description describe(int signal) {
            switch (signal) {
                case SIGSEGV:
                    return {"SIGSEGV", "The game used memory that was not there"};
                case SIGBUS:
                    return {"SIGBUS", "The game used memory in a wrong way"};
                case SIGABRT:
                    return {"SIGABRT", "The game stopped itself after an error"};
                case SIGFPE:
                    return {"SIGFPE", "The game made an impossible calculation"};
                case SIGILL:
                    return {"SIGILL", "The game ran an instruction the processor does not know"};
                case SIGTRAP:
                    return {"SIGTRAP", "The game stopped itself after an error"};
                default:
                    return {"UNKNOWN", "The game stopped unexpectedly"};
            }
        }

        class StaticText final : public Output {
        public:
            StaticText(char *text, std::size_t size) : text_(text), size_(size) {
                text_[0] = '\0';
            }

            void put(std::string_view piece) override {
                for (const char character: piece) {
                    if (used_ + 1 >= size_)
                        return;
                    text_[used_++] = character;
                    text_[used_] = '\0';
                }
            }

        private:
            char *text_;
            std::size_t size_;
            std::size_t used_ = 0;
        };

        const char *pathTo(const char *file) {
            StaticText path(sPath, sizeof(sPath));
            path.put(sFolder);
            path.put("/");
            path.put(sReportName);
            if (file) {
                path.put("/");
                path.put(file);
            }
            return sPath;
        }

        void nameReport(std::int64_t timestamp) {
            StaticText name(sReportName, sizeof(sReportName));
            name.put(crash_handler::kFolderPrefix);
            name.number(timestamp);
        }

#if defined(__APPLE__)
        constexpr std::uint32_t kMaxModules = 2048;

        struct Module {
            std::uintptr_t base;
            const char *path;
        };

        Module sModules[kMaxModules];
        std::atomic<std::uint32_t> sModuleCount{0};

        void rememberModule(const mach_header *header, std::intptr_t) {
            Dl_info info{};
            const std::uint32_t index = sModuleCount.load();
            if (index >= kMaxModules || !dladdr(header, &info))
                return;
            sModules[index] = {reinterpret_cast<std::uintptr_t>(header), info.dli_fname};
            sModuleCount.store(index + 1);
        }

        void rememberModules() {
            _dyld_register_func_for_add_image(rememberModule);
        }

        void writeModules(Output &output) {
            const std::uint32_t count = sModuleCount.load();
            for (std::uint32_t index = 0; index < count; ++index) {
                output.hex(sModules[index].base);
                output.put(" ");
                output.put(sModules[index].path);
                output.put("\n");
            }
        }

        int captureFrames() {
            return backtrace(sFrames, kMaxFrames);
        }
#else
        void rememberModules() {}

        void writeModules(Output &output) {
            const int maps = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
            if (maps < 0)
                return;
            static char chunk[4096];
            ssize_t length = 0;
            while ((length = read(maps, chunk, sizeof(chunk))) > 0)
                output.put(std::string_view(chunk, static_cast<std::size_t>(length)));
            close(maps);
        }

        struct FrameCursor {
            int count = 0;
        };

        _Unwind_Reason_Code addFrame(_Unwind_Context *context, void *argument) {
            auto *cursor = static_cast<FrameCursor *>(argument);
            const std::uintptr_t address = _Unwind_GetIP(context);
            if (address)
                sFrames[cursor->count++] = reinterpret_cast<void *>(address);
            return cursor->count < kMaxFrames ? _URC_NO_REASON : _URC_END_OF_STACK;
        }

        int captureFrames() {
            FrameCursor cursor;
            _Unwind_Backtrace(addFrame, &cursor);
            return cursor.count;
        }
#endif

        void writeRegister(Output &output, const char *name, std::uint64_t value) {
            output.put("  ");
            output.put(name);
            output.put("=");
            output.hex(value, 16);
            output.put("\n");
        }

        std::uint64_t writeRegisters(Output &output, const ucontext_t *context) {
            output.put("\nRegisters:\n");
#if defined(__APPLE__) && defined(__arm64__)
            const auto &state = context->uc_mcontext->__ss;
            for (int index = 0; index < 29; ++index) {
                output.put("  X");
                output.number(index);
                output.put("=");
                output.hex(state.__x[index], 16);
                output.put("\n");
            }
            writeRegister(output, "FP", state.__fp);
            writeRegister(output, "LR", state.__lr);
            writeRegister(output, "SP", state.__sp);
            writeRegister(output, "PC", state.__pc);
            return state.__pc;
#elif defined(__APPLE__) && defined(__x86_64__)
            const auto &state = context->uc_mcontext->__ss;
            writeRegister(output, "RAX", state.__rax);
            writeRegister(output, "RBX", state.__rbx);
            writeRegister(output, "RCX", state.__rcx);
            writeRegister(output, "RDX", state.__rdx);
            writeRegister(output, "RSI", state.__rsi);
            writeRegister(output, "RDI", state.__rdi);
            writeRegister(output, "RBP", state.__rbp);
            writeRegister(output, "RSP", state.__rsp);
            writeRegister(output, "RIP", state.__rip);
            return state.__rip;
#elif defined(__aarch64__)
            const mcontext_t &state = context->uc_mcontext;
            for (int index = 0; index < 31; ++index) {
                output.put("  X");
                output.number(index);
                output.put("=");
                output.hex(state.regs[index], 16);
                output.put("\n");
            }
            writeRegister(output, "SP", state.sp);
            writeRegister(output, "PC", state.pc);
            return state.pc;
#elif defined(__x86_64__)
            constexpr struct {
                const char *name;
                int index;
            } registers[] = {{"RAX", REG_RAX}, {"RBX", REG_RBX}, {"RCX", REG_RCX}, {"RDX", REG_RDX}, {"RSI", REG_RSI}, {"RDI", REG_RDI},
                             {"RBP", REG_RBP}, {"RSP", REG_RSP}, {"R8", REG_R8},   {"R9", REG_R9},   {"R10", REG_R10}, {"R11", REG_R11},
                             {"R12", REG_R12}, {"R13", REG_R13}, {"R14", REG_R14}, {"R15", REG_R15}, {"RIP", REG_RIP}};
            for (const auto &entry: registers)
                writeRegister(output, entry.name, static_cast<std::uint64_t>(context->uc_mcontext.gregs[entry.index]));
            return static_cast<std::uint64_t>(context->uc_mcontext.gregs[REG_RIP]);
#else
            (void) context;
            return 0;
#endif
        }

        void writeFrame(Output &output, int index, std::uintptr_t address) {
            output.put("  [");
            output.number(index);
            output.put("] 0x");
            output.hex(address, 16);
            output.put("\n");
        }

        int firstGameFrame(int count, std::uint64_t faultingInstruction) {
            for (int frame = 0; frame < count; ++frame) {
                if (reinterpret_cast<std::uintptr_t>(sFrames[frame]) == faultingInstruction)
                    return frame + 1;
            }
            return 0;
        }

        void writeFrames(Output &output, std::uint64_t faultingInstruction) {
            output.put("\nStack Trace:\n");
            int index = 0;
            if (faultingInstruction)
                writeFrame(output, index++, static_cast<std::uintptr_t>(faultingInstruction));

            const int count = captureFrames();
            for (int frame = firstGameFrame(count, faultingInstruction); frame < count; ++frame)
                writeFrame(output, index++, reinterpret_cast<std::uintptr_t>(sFrames[frame]));
        }

        void writeTrace(const Description &description, const siginfo_t *info, const ucontext_t *context, std::int64_t timestamp) {
            DescriptorOutput output(pathTo(crash_handler::kTextFile));
            output.put("=== CRASH REPORT ===\nVersion: " APP_VERSION "\nBuild:   ");
            output.put(crash_handler::buildStamp());
            output.put("\nTimestamp: ");
            output.number(timestamp);
            output.put("\nGame Base: 0x");
            output.hex(sGameBase);
            output.put("\n\nException: ");
            output.put(description.name);
            output.put("\nAddress:   0x");
            output.hex(reinterpret_cast<std::uintptr_t>(info->si_addr), 16);
            output.put("\n");
            crash_handler::writeRunningMod(output);
            writeFrames(output, writeRegisters(output, context));
            output.put("\n=== END CRASH REPORT ===\n");
        }

        void writeFiles(int signal, const siginfo_t *info, const ucontext_t *context) {
            const std::int64_t timestamp = time(nullptr);
            const Description description = describe(signal);
            nameReport(timestamp);
            mkdir(pathTo(nullptr), 0700);

            if (!crash_handler::reporterEnabled())
                DescriptorOutput handled(pathTo(crash_handler::kHandledFile));
            writeTrace(description, info, context, timestamp);
            {
                DescriptorOutput output(pathTo(crash_handler::kLogFile));
                log_ring::write(output);
            }
            {
                DescriptorOutput output(pathTo(crash_handler::kModulesFile));
                writeModules(output);
            }
            DescriptorOutput output(pathTo(crash_handler::kReportFile));
            crash_handler::writeReport(output, {sReportName, description.summary, description.name, timestamp});
        }

        void waitForLog() {
            const timespec pause = {0, kLogDrainNanoseconds};
            nanosleep(&pause, nullptr);
        }

        void waitForExit() {
            for (;;)
                pause();
        }

        void passOn(int signal, const siginfo_t *info) {
            for (int index = 0; index < kSignalCount; ++index)
                sigaction(kSignals[index], &sPrevious[index], nullptr);
            const bool repeatsByItself = info->si_code > 0 && signal != SIGABRT && signal != SIGTRAP;
            if (!repeatsByItself)
                raise(signal);
        }

        void onCrash(int signal, siginfo_t *info, void *context) {
            if (sCrashing.test_and_set()) {
                if (!pthread_equal(sCrashedThread, pthread_self()))
                    waitForExit();
                passOn(signal, info);
                return;
            }
            sCrashedThread = pthread_self();

            waitForLog();
            writeFiles(signal, info, static_cast<const ucontext_t *>(context));
            if (crash_handler::reporterEnabled())
                process::startCrashReporter(sReportName);
            passOn(signal, info);
        }

        void loadUnwinder() {
            captureFrames();
        }
    }

    void install() {
        privacy::rememberUser();
        process::rememberExecutable();
        rememberSystemFacts();
        rememberModules();
        loadUnwinder();

        std::snprintf(sFolder, sizeof(sFolder), "%s", crash_handler::GetCrashDumpDirectory().c_str());
        Dl_info game{};
        if (dladdr(reinterpret_cast<const void *>(&install), &game))
            sGameBase = reinterpret_cast<std::uintptr_t>(game.dli_fbase);

        stack_t stack{};
        stack.ss_sp = sAlternateStack;
        stack.ss_size = sizeof(sAlternateStack);
        sigaltstack(&stack, nullptr);

        struct sigaction action{};
        action.sa_sigaction = onCrash;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK;
        sigemptyset(&action.sa_mask);
        for (int index = 0; index < kSignalCount; ++index)
            sigaction(kSignals[index], &action, &sPrevious[index]);

        LOG_INFO("Crash handler armed (reports -> {})", sFolder);
    }
}
