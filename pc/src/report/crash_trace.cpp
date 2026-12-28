#include "cr/report/crash_trace.hpp"

#include "cr/platform/common/crash_handler.hpp"

#include <fstream>
#include <iterator>
#include <string_view>
#include <system_error>

#if !defined(_WIN32) && !defined(__SWITCH__)
#include <cstdint>
#include <cstdlib>
#include <map>
#include <sstream>
#include <vector>

#include <cxxabi.h>
#include <dlfcn.h>
#endif

namespace cr::report::crash_trace {
    namespace {
        namespace fs = std::filesystem;
        namespace crash_handler = platform::common::crash_handler;

        std::string readText(const fs::path &path) {
            std::ifstream file(path, std::ios::binary);
            return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        }

        std::string withoutCarriageReturns(std::string text) {
            std::erase(text, '\r');
            return text;
        }

        std::string section(const std::string &text, std::string_view heading) {
            const std::size_t start = text.find(heading);
            if (start == std::string::npos)
                return {};
            const std::size_t end = text.find("\n\n", start);
            return text.substr(start, end == std::string::npos ? end : end - start);
        }

#if !defined(_WIN32) && !defined(__SWITCH__)
        struct Module {
            std::uintptr_t base = 0;
            std::string name;
        };

        struct Modules {
            std::map<std::uintptr_t, Module> byStart;
            std::uintptr_t gameBase = 0;
            bool sameBuild = false;
        };

        std::uintptr_t parseAddress(const std::string &text) {
            return static_cast<std::uintptr_t>(std::strtoull(text.c_str(), nullptr, 16));
        }

        std::string valueAfter(const std::string &text, std::string_view label) {
            const std::size_t start = text.find(label);
            if (start == std::string::npos)
                return {};
            const std::size_t valueStart = start + label.size();
            return text.substr(valueStart, text.find('\n', valueStart) - valueStart);
        }

        Modules readModules(const fs::path &path, const std::string &trace) {
            Modules modules;
            modules.gameBase = parseAddress(valueAfter(trace, "Game Base: "));
            modules.sameBuild = valueAfter(trace, "Build:   ") == crash_handler::buildStamp();

            std::map<std::string, std::uintptr_t> bases;
            std::ifstream file(path);
            std::string line;
            while (std::getline(file, line)) {
                const std::size_t pathStart = line.find('/');
                if (pathStart == std::string::npos)
                    continue;
                const std::uintptr_t start = parseAddress(line);
                const std::string modulePath = line.substr(pathStart);
                const std::uintptr_t base = bases.emplace(modulePath, start).first->second;
                modules.byStart[start] = {base, fs::path(modulePath).filename().string()};
            }
            return modules;
        }

        std::string offsetText(std::uintptr_t offset) {
            std::ostringstream text;
            text << "+0x" << std::hex << std::uppercase << offset;
            return text.str();
        }

        std::string symbolName(std::uintptr_t offset) {
            Dl_info game{};
            if (!dladdr(reinterpret_cast<const void *>(&nameFrames), &game))
                return {};
            const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(game.dli_fbase) + offset;
            Dl_info symbol{};
            if (!dladdr(reinterpret_cast<const void *>(address), &symbol) || !symbol.dli_sname || symbol.dli_fbase != game.dli_fbase)
                return {};

            int status = 0;
            char *readable = abi::__cxa_demangle(symbol.dli_sname, nullptr, nullptr, &status);
            const std::string name = status == 0 && readable ? readable : symbol.dli_sname;
            std::free(readable);
            return "  " + name + offsetText(address - reinterpret_cast<std::uintptr_t>(symbol.dli_saddr));
        }

        std::string describeFrame(const Modules &modules, std::uintptr_t address) {
            auto next = modules.byStart.upper_bound(address);
            if (next == modules.byStart.begin())
                return {};
            const Module &module = std::prev(next)->second;
            const std::uintptr_t offset = address - module.base;
            const std::string place = "  " + module.name + offsetText(offset);
            return module.base == modules.gameBase && modules.sameBuild ? place + symbolName(offset) : place;
        }
#endif
    }

    void nameFrames(const fs::path &folder) {
#if !defined(_WIN32) && !defined(__SWITCH__)
        const fs::path modulesPath = folder / crash_handler::kModulesFile;
        std::error_code ec;
        if (!fs::exists(modulesPath, ec))
            return;

        const fs::path tracePath = folder / crash_handler::kTextFile;
        const std::string trace = readText(tracePath);
        const Modules modules = readModules(modulesPath, trace);

        std::istringstream lines(trace);
        std::string named;
        std::string line;
        while (std::getline(lines, line)) {
            const std::size_t address = line.starts_with("  [") ? line.find("0x") : std::string::npos;
            named += line;
            if (address != std::string::npos)
                named += describeFrame(modules, parseAddress(line.substr(address)));
            named += '\n';
        }

        std::ofstream(tracePath, std::ios::binary | std::ios::trunc) << named;
        fs::remove(modulesPath, ec);
#else
        (void) folder;
#endif
    }

    std::string details(const fs::path &folder) {
        const std::string trace = withoutCarriageReturns(readText(folder / crash_handler::kTextFile));
        return section(trace, "Exception: ") + "\n\n" + section(trace, "Stack Trace:");
    }
}
