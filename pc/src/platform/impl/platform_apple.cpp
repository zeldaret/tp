#include "cr/platform/impl/platform_apple.hpp"

#if !PLATFORM_IOS
#include "cr/platform/common/signal_crash.hpp"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <execinfo.h>
#include <mach/mach.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/ucontext.h>

namespace cr::platform::impl {

    std::string PlatformApple::GetName() const {
        return "macOS (SDL)";
    }

    const char* PlatformApple::GetDefaultGpuDriver() const {
        return nullptr;
    }

    size_t PlatformApple::GetMemoryFootprint() const {
        task_vm_info_data_t info;
        mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
        if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&info, &count) != KERN_SUCCESS)
            return 0;
        return (size_t)info.phys_footprint;
    }

#if !PLATFORM_IOS
    void PlatformApple::InstallCrashHandler() {
        cr::platform::common::signal_crash::install();
    }
#endif

    void PlatformApple::WriteBacktrace(FILE* log) {
        void* frames[64];
        int   nframes = backtrace(frames, 64);
        char** syms   = backtrace_symbols(frames, nframes);
        if (syms) {
            for (int i = 0; i < nframes; i++)
                fprintf(log, "  [%02d] %s\n", i, syms[i]);
            free(syms);
        }
    }

    void PlatformApple::WriteMemoryInfo(FILE* log) {
        int64_t memBytes = 0;
        size_t  len      = sizeof(memBytes);
        if (sysctlbyname("hw.memsize", &memBytes, &len, NULL, 0) == 0)
            fprintf(log, "  RAM: %lld MB total\n", memBytes / (1024*1024));

        int32_t ncpu = 0;
        size_t  ncpuLen = sizeof(ncpu);
        if (sysctlbyname("hw.logicalcpu", &ncpu, &ncpuLen, NULL, 0) == 0 && ncpu > 0)
            fprintf(log, "  Processors: %d\n", ncpu);
    }

    void PlatformApple::WriteRegisters(FILE* log, void* ctx) {
        if (!ctx) return;
        ucontext_t* uc = (ucontext_t*)ctx;

#if defined(__x86_64__)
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

#elif defined(__arm64__)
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
}
