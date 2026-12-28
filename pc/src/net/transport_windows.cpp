#include "cr/net/transport.hpp"

#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

#include <windows.h>
#include <winhttp.h>

namespace cr::net {
    namespace {
        constexpr wchar_t userAgent[] = L"CourageReborn";
        constexpr int connectTimeoutMS = 10000;
        constexpr int transferTimeoutMS = 30000;
        constexpr std::size_t uploadChunkBytes = 64 * 1024;

        struct HandleCloser {
            void operator()(HINTERNET handle) const {
                WinHttpCloseHandle(handle);
            }
        };

        using Handle = std::unique_ptr<void, HandleCloser>;

        std::wstring widen(const std::string &text) {
            if (text.empty())
                return {};
            const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
            std::wstring wide(length, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
            return wide;
        }

        std::string failure(const char *step) {
            return std::string(step) + " failed (" + std::to_string(GetLastError()) + ")";
        }

        std::mutex connectionsMutex;
        HINTERNET sharedSession = nullptr;
        std::map<std::pair<std::wstring, INTERNET_PORT>, HINTERNET> connections;

        HINTERNET connectionFor(const std::wstring &host, INTERNET_PORT port) {
            std::lock_guard lock(connectionsMutex);
            if (!sharedSession) {
                sharedSession = WinHttpOpen(userAgent, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
                if (!sharedSession)
                    return nullptr;
                WinHttpSetTimeouts(sharedSession, connectTimeoutMS, connectTimeoutMS, transferTimeoutMS, transferTimeoutMS);
            }

            const auto key = std::make_pair(host, port);
            if (const auto found = connections.find(key); found != connections.end())
                return found->second;

            HINTERNET connection = WinHttpConnect(sharedSession, host.c_str(), port, 0);
            if (connection)
                connections.emplace(key, connection);
            return connection;
        }

        bool sendBody(HINTERNET request, const Transfer &transfer, std::string &error) {
            const std::string &body = *transfer.body;
            const std::wstring header = L"Content-Type: " + widen(transfer.contentType);
            const auto total = static_cast<DWORD>(body.size());
            if (!WinHttpSendRequest(request, header.c_str(), static_cast<DWORD>(-1), WINHTTP_NO_REQUEST_DATA, 0, total, 0)) {
                error = failure("connecting");
                return false;
            }

            std::size_t sent = 0;
            while (sent < body.size()) {
                const auto size = static_cast<DWORD>((std::min)(uploadChunkBytes, body.size() - sent));
                DWORD written = 0;
                if (!WinHttpWriteData(request, body.data() + sent, size, &written)) {
                    error = failure("uploading");
                    return false;
                }
                sent += written;
                if (transfer.sent && !transfer.sent(sent, body.size())) {
                    error = "transfer canceled";
                    return false;
                }
            }
            return true;
        }

        bool sendRequest(HINTERNET request, const Transfer &transfer, std::string &error) {
            if (transfer.body)
                return sendBody(request, transfer, error);
            if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
                return true;
            error = failure("sending the request");
            return false;
        }
    }

    bool available() {
        return true;
    }

    Response send(const std::string &url, const Transfer &transfer) {
        Response response;
        const std::wstring wideUrl = widen(url);

        URL_COMPONENTS parts{};
        parts.dwStructSize = sizeof(parts);
        parts.dwHostNameLength = static_cast<DWORD>(-1);
        parts.dwUrlPathLength = static_cast<DWORD>(-1);
        parts.dwExtraInfoLength = static_cast<DWORD>(-1);
        if (!WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &parts)) {
            response.error = failure("reading the url");
            return response;
        }

        const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
        std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
        if (parts.dwExtraInfoLength > 0)
            path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);

        HINTERNET connection = connectionFor(host, parts.nPort);
        if (!connection) {
            response.error = failure("opening a connection");
            return response;
        }

        const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
        Handle request(WinHttpOpenRequest(connection, transfer.post ? L"POST" : L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                          WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
        if (!request) {
            response.error = failure("connecting");
            return response;
        }

        if (!sendRequest(request.get(), transfer, response.error))
            return response;
        if (!WinHttpReceiveResponse(request.get(), nullptr)) {
            response.error = failure("sending the request");
            return response;
        }

        DWORD status = 0;
        DWORD statusSize = sizeof(status);
        WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status,
                            &statusSize, WINHTTP_NO_HEADER_INDEX);
        response.status = static_cast<int>(status);

        if (transfer.started) {
            DWORD length = 0;
            DWORD lengthSize = sizeof(length);
            const bool known = WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
                                                   WINHTTP_HEADER_NAME_BY_INDEX, &length, &lengthSize, WINHTTP_NO_HEADER_INDEX);
            transfer.started(known ? length : 0);
        }

        std::vector<char> buffer(64 * 1024);
        for (;;) {
            DWORD read = 0;
            if (!WinHttpReadData(request.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &read)) {
                response.error = failure("reading the response");
                return response;
            }
            if (read == 0)
                break;
            if (!transfer.received(buffer.data(), read)) {
                response.error = "transfer canceled";
                return response;
            }
        }
        return response;
    }
}
