#include "cr/modbrowser/instance.hpp"
#include "cr/core/platform/windows.hpp"
#include "cr/modbrowser/links.hpp"
#include "cr/utility/log.hpp"
CR_FILENAME_LOGGER();

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

namespace cr::modbrowser {
    namespace {
        constexpr wchar_t pipeName[] = L"\\\\.\\pipe\\CourageReborn.Links";
        constexpr DWORD maxMessageBytes = 4096;
        constexpr DWORD connectWaitMS = 1500;

        constexpr auto wakeRetry = std::chrono::milliseconds(10);

        std::thread listener;
        std::atomic<bool> stopping{false};
        std::atomic<bool> listening{false};

        std::wstring widen(const std::string &text) {
            const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
            std::wstring wide(length, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
            return wide;
        }

        std::wstring executablePath() {
            std::vector<wchar_t> buffer(MAX_PATH);
            for (;;) {
                const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
                if (length < buffer.size())
                    return std::wstring(buffer.data(), length);
                buffer.resize(buffer.size() * 2);
            }
        }

        std::wstring registryValue(const std::wstring &key) {
            DWORD size = 0;
            if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS)
                return {};
            std::wstring value(size / sizeof(wchar_t), L'\0');
            if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, value.data(), &size) != ERROR_SUCCESS)
                return {};
            value.resize(wcslen(value.c_str()));
            return value;
        }

        bool writeRegistryValue(const std::wstring &key, const wchar_t *name, const std::wstring &value) {
            const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
            return RegSetKeyValueW(HKEY_CURRENT_USER, key.c_str(), name, REG_SZ, value.c_str(), bytes) == ERROR_SUCCESS;
        }

        std::string readMessage(HANDLE pipe) {
            std::string message;
            char buffer[512];
            DWORD read = 0;
            while (message.size() < maxMessageBytes && ReadFile(pipe, buffer, sizeof(buffer), &read, nullptr) && read > 0)
                message.append(buffer, read);
            return message;
        }

        void serveLinks(const LinkReceiver &receiver) {
            while (!stopping) {
                HANDLE pipe = CreateNamedPipeW(pipeName, PIPE_ACCESS_INBOUND | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                               PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 0,
                                               maxMessageBytes, 0, nullptr);
                if (pipe == INVALID_HANDLE_VALUE) {
                    LOG_WARN("not listening for mod links, another game window owns them ({})", GetLastError());
                    return;
                }

                const bool connected = ConnectNamedPipe(pipe, nullptr) || GetLastError() == ERROR_PIPE_CONNECTED;
                if (connected && !stopping) {
                    const std::string message = readMessage(pipe);
                    if (!message.empty())
                        receiver(message);
                }
                DisconnectNamedPipe(pipe);
                CloseHandle(pipe);
            }
        }

        void wakeListener() {
            HANDLE wake = CreateFileW(pipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (wake != INVALID_HANDLE_VALUE)
                CloseHandle(wake);
        }
    }

    bool forwardToRunningGame(const std::string &link) {
        if (!WaitNamedPipeW(pipeName, connectWaitMS))
            return false;

        HANDLE pipe = CreateFileW(pipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe == INVALID_HANDLE_VALUE)
            return false;

        AllowSetForegroundWindow(ASFW_ANY);
        DWORD written = 0;
        const bool sent = WriteFile(pipe, link.data(), static_cast<DWORD>(link.size()), &written, nullptr) && written == link.size();
        CloseHandle(pipe);
        return sent;
    }

    void enterGameFolder() {
        const std::wstring executable = executablePath();
        const std::size_t slash = executable.find_last_of(L"\\/");
        if (slash != std::wstring::npos)
            SetCurrentDirectoryW(executable.substr(0, slash).c_str());
    }

    void registerLinkHandler() {
        const std::wstring classKey = L"Software\\Classes\\" + widen(linkScheme);
        const std::wstring commandKey = classKey + L"\\shell\\open\\command";
        const std::wstring executable = executablePath();
        const std::wstring command = L"\"" + executable + L"\" \"%1\"";
        if (registryValue(commandKey) == command)
            return;

        const bool registered = writeRegistryValue(classKey, nullptr, L"URL:Courage Reborn") && writeRegistryValue(classKey, L"URL Protocol", L"") &&
                                writeRegistryValue(classKey + L"\\DefaultIcon", nullptr, L"\"" + executable + L"\",0") &&
                                writeRegistryValue(commandKey, nullptr, command);
        if (registered)
            LOG_INFO("registered {}:// links for this game", linkScheme);
        else
            LOG_WARN("could not register {}:// links", linkScheme);
    }

    void startLinkListener(LinkReceiver receiver) {
        if (listener.joinable())
            return;
        stopping = false;
        listening = true;
        listener = std::thread([receiver = std::move(receiver)] {
            serveLinks(receiver);
            listening = false;
        });
    }

    void stopLinkListener() {
        if (!listener.joinable())
            return;
        stopping = true;
        while (listening) {
            wakeListener();
            std::this_thread::sleep_for(wakeRetry);
        }
        listener.join();
    }
}
