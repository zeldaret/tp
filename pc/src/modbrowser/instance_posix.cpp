#include "cr/modbrowser/instance.hpp"
#include "cr/modbrowser/links.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <thread>

namespace cr::modbrowser {
    namespace {
        namespace fs = std::filesystem;

        constexpr std::size_t maxMessageBytes = 4096;
        constexpr int pollIntervalMS = 250;

        std::thread listener;
        std::atomic<bool> stopping{false};

        fs::path socketPath() {
            const char *runtime = std::getenv("XDG_RUNTIME_DIR");
            if (runtime && *runtime)
                return fs::path(runtime) / "couragereborn-links.sock";
            return fs::temp_directory_path() / ("couragereborn-links-" + std::to_string(getuid()) + ".sock");
        }

        bool socketAddress(sockaddr_un &address) {
            const std::string path = socketPath().string();
            if (path.size() >= sizeof(address.sun_path))
                return false;
            address = {};
            address.sun_family = AF_UNIX;
            std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
            return true;
        }

        int connectToGame() {
            sockaddr_un address;
            const int socketHandle = socket(AF_UNIX, SOCK_STREAM, 0);
            if (socketHandle < 0)
                return -1;
            if (!socketAddress(address) || connect(socketHandle, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0) {
                close(socketHandle);
                return -1;
            }
            return socketHandle;
        }

        int bindListener() {
            sockaddr_un address;
            const int socketHandle = socket(AF_UNIX, SOCK_STREAM, 0);
            if (socketHandle < 0 || !socketAddress(address))
                return -1;

            const int existing = connectToGame();
            if (existing >= 0) {
                close(existing);
                close(socketHandle);
                return -1;
            }
            unlink(address.sun_path);
            if (bind(socketHandle, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 || ::listen(socketHandle, 4) != 0) {
                close(socketHandle);
                return -1;
            }
            return socketHandle;
        }

        std::string readMessage(int connection) {
            std::string message;
            char buffer[512];
            ssize_t read = 0;
            while (message.size() < maxMessageBytes && (read = recv(connection, buffer, sizeof(buffer), 0)) > 0)
                message.append(buffer, static_cast<std::size_t>(read));
            return message;
        }

        void serveLinks(int socketHandle, const LinkReceiver &receiver) {
            pollfd watch{socketHandle, POLLIN, 0};
            while (!stopping) {
                if (poll(&watch, 1, pollIntervalMS) <= 0)
                    continue;
                const int connection = accept(socketHandle, nullptr, nullptr);
                if (connection < 0)
                    continue;
                const std::string message = readMessage(connection);
                close(connection);
                if (!message.empty())
                    receiver(message);
            }
            close(socketHandle);
            unlink(socketPath().c_str());
        }

#if defined(__linux__) && !defined(__ANDROID__)
        fs::path executablePath() {
            std::error_code ec;
            return fs::read_symlink("/proc/self/exe", ec);
        }

        fs::path applicationsFolder() {
            const char *data = std::getenv("XDG_DATA_HOME");
            if (data && *data)
                return fs::path(data) / "applications";
            const char *home = std::getenv("HOME");
            return home && *home ? fs::path(home) / ".local/share/applications" : fs::path();
        }

        std::string desktopEntry(const fs::path &executable) {
            std::ostringstream entry;
            entry << "[Desktop Entry]\n"
                  << "Type=Application\n"
                  << "Name=Courage Reborn\n"
                  << "Exec=\"" << executable.string() << "\" %u\n"
                  << "NoDisplay=true\n"
                  << "MimeType=x-scheme-handler/" << linkScheme << ";\n";
            return entry.str();
        }
#endif
    }

    bool forwardToRunningGame(const std::string &link) {
        const int connection = connectToGame();
        if (connection < 0)
            return false;
        const bool sent = send(connection, link.data(), link.size(), 0) == static_cast<ssize_t>(link.size());
        close(connection);
        return sent;
    }

    void enterGameFolder() {
    }

    void registerLinkHandler() {
#if defined(__linux__) && !defined(__ANDROID__)
        const fs::path executable = executablePath();
        const fs::path folder = applicationsFolder();
        if (executable.empty() || folder.empty())
            return;

        const std::string desktopName = std::string(linkScheme) + "-links.desktop";
        const fs::path file = folder / desktopName;
        const std::string entry = desktopEntry(executable);
        std::ifstream current(file);
        const std::string existing((std::istreambuf_iterator<char>(current)), std::istreambuf_iterator<char>());
        if (existing == entry)
            return;

        std::error_code ec;
        fs::create_directories(folder, ec);
        std::ofstream(file, std::ios::trunc) << entry;
        const std::string command = "xdg-mime default " + desktopName + " x-scheme-handler/" + linkScheme + " >/dev/null 2>&1";
        if (std::system(command.c_str()) == 0)
            LOG_INFO("registered {}:// links for this game", linkScheme);
        else
            LOG_WARN("wrote {} but xdg-mime could not make it the {}:// handler", file.string(), linkScheme);
#endif
    }

    void startLinkListener(LinkReceiver receiver) {
        if (listener.joinable())
            return;
        const int socketHandle = bindListener();
        if (socketHandle < 0) {
            LOG_WARN("not listening for mod links on {}", socketPath().string());
            return;
        }
        stopping = false;
        listener = std::thread([socketHandle, receiver = std::move(receiver)] { serveLinks(socketHandle, receiver); });
    }

    void stopLinkListener() {
        if (!listener.joinable())
            return;
        stopping = true;
        listener.join();
    }
}
