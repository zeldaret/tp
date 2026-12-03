#include "cr/net/transport.hpp"

#include <memory>
#include <vector>

#include <windows.h>
#include <winhttp.h>

namespace cr::net {
    namespace {
        constexpr wchar_t userAgent[] = L"CourageReborn";
        constexpr int connectTimeoutMS = 10000;
        constexpr int transferTimeoutMS = 30000;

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

        Handle session(WinHttpOpen(userAgent, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!session) {
            response.error = failure("opening a connection");
            return response;
        }
        WinHttpSetTimeouts(session.get(), connectTimeoutMS, connectTimeoutMS, transferTimeoutMS, transferTimeoutMS);

        Handle connection(WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0));
        const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
        Handle request(connection ? WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                                       WINHTTP_DEFAULT_ACCEPT_TYPES, flags)
                                  : nullptr);
        if (!request) {
            response.error = failure("connecting");
            return response;
        }

        if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request.get(), nullptr)) {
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
