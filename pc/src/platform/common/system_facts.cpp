#include "cr/platform/common/system_facts.hpp"

#include "cr/platform/common/crash_handler.hpp"

#include <SDL3/SDL_cpuinfo.h>

#include <fstream>
#include <string>
#include <string_view>

#if defined(_WIN32)
#include "cr/core/platform/windows.hpp"
#elif defined(__ANDROID__)
#include <sys/system_properties.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#endif

namespace cr::platform::common {
    namespace {
        constexpr int kMegabytesPerGigabyte = 1024;

#if defined(_WIN32)
        constexpr DWORD kFirstWindows11Build = 22000;

        std::string systemName() {
            using GetVersionFunction = LONG(WINAPI *)(OSVERSIONINFOW *);
            OSVERSIONINFOW version{};
            version.dwOSVersionInfoSize = sizeof(version);
            const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
            const auto getVersion = ntdll ? reinterpret_cast<GetVersionFunction>(reinterpret_cast<void *>(GetProcAddress(ntdll, "RtlGetVersion"))) : nullptr;
            if (!getVersion || getVersion(&version) != 0)
                return "Windows";

            const bool isWindows11 = version.dwMajorVersion == 10 && version.dwBuildNumber >= kFirstWindows11Build;
            const std::string name = isWindows11 ? "11" : std::to_string(version.dwMajorVersion);
            return "Windows " + name + " (build " + std::to_string(version.dwBuildNumber) + ")";
        }
#elif defined(__ANDROID__)
        std::string property(const char *name) {
            char value[PROP_VALUE_MAX] = {};
            __system_property_get(name, value);
            return value;
        }

        std::string systemName() {
            return "Android " + property("ro.build.version.release") + ", " + property("ro.product.manufacturer") + " " + property("ro.product.model");
        }
#elif defined(__APPLE__)
        std::string systemName() {
            char version[64] = {};
            std::size_t size = sizeof(version);
            if (sysctlbyname("kern.osproductversion", version, &size, nullptr, 0) != 0)
                return "macOS";
            return std::string("macOS ") + version;
        }
#else
        std::string systemName() {
            constexpr std::string_view key = "PRETTY_NAME=\"";
            std::ifstream release("/etc/os-release");
            std::string line;
            while (std::getline(release, line)) {
                if (line.starts_with(key) && line.back() == '"')
                    return line.substr(key.size(), line.size() - key.size() - 1);
            }
            return "Linux";
        }
#endif

        const char *architecture() {
#if defined(_M_X64) || defined(__x86_64__)
            return "x64";
#elif defined(_M_ARM64) || defined(__aarch64__)
            return "arm64";
#elif defined(_M_IX86) || defined(__i386__)
            return "x86";
#else
            return "other";
#endif
        }
    }

    void rememberSystemFacts() {
        const int gigabytes = (SDL_GetSystemRAM() + kMegabytesPerGigabyte / 2) / kMegabytesPerGigabyte;
        crash_handler::setSystem(systemName() + ", " + architecture());
        crash_handler::setMemory(std::to_string(gigabytes) + " GB");
    }
}
