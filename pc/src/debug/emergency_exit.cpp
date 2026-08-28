#include "cr/cr.hpp"

#include <cstdlib>
#include <csignal>

#ifdef _WIN32
#include <windows.h>
#endif

namespace cr::debug {

static void emergencyExitHandler(int signal) {
    (void)signal;

    std::_Exit(130);
}

#ifdef _WIN32

static BOOL WINAPI consoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            std::_Exit(130);
            return TRUE;

        default:
            return FALSE;
    }
}

#endif

void installEmergencyExit() {
    std::signal(SIGINT, emergencyExitHandler);

#ifdef SIGTERM
    std::signal(SIGTERM, emergencyExitHandler);
#endif

#ifdef _WIN32
    SetConsoleCtrlHandler(consoleCtrlHandler, TRUE);
#endif
}

} // namespace mega::debug
