#include "cr/platform/impl/platform_linux.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <execinfo.h>
#include <sys/sysinfo.h>
#include <ucontext.h>
#include <unistd.h>

namespace cr::platform::impl {

    std::string PlatformLinux::GetName() const {
        return "Linux (SDL)";
    }

    void PlatformLinux::WriteBacktrace(FILE* log) {
        void* frames[64];
        int   nframes = backtrace(frames, 64);
        char** syms   = backtrace_symbols(frames, nframes);
        if (syms) {
            for (int i = 0; i < nframes; i++)
                fprintf(log, "  [%02d] %s\n", i, syms[i]);
            free(syms);
        }
    }

    void PlatformLinux::WriteMemoryInfo(FILE* log) {
        struct sysinfo si;
        if (sysinfo(&si) == 0) {
            unsigned long long total = (unsigned long long)si.totalram * si.mem_unit / (1024*1024);
            unsigned long long free_ = (unsigned long long)si.freeram  * si.mem_unit / (1024*1024);
            fprintf(log, "  RAM: %llu MB total, %llu MB available\n", total, free_);
        }

        long nprocs = sysconf(_SC_NPROCESSORS_ONLN);
        if (nprocs > 0)
            fprintf(log, "  Processors: %ld\n", nprocs);
    }

    void PlatformLinux::WriteRegisters(FILE* log, void* ctx) {
        if (!ctx) return;
        ucontext_t* uc = (ucontext_t*)ctx;

#if defined(__x86_64__)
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

#elif defined(__i386__)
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
#else
        (void)log; (void)uc;
#endif
    }
}
