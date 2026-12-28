#include "cr/report/upload.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iterator>
#include <random>

namespace cr::report {
    namespace {
        constexpr const char *baseUrl = "https://api.linifadomra.com/api/v1";
        constexpr const char *reportsPath = "/reports";

        std::string newBoundary() {
            constexpr char digits[] = "0123456789abcdef";
            std::random_device random;
            std::string boundary = "courage-reborn-";
            for (int index = 0; index < 32; ++index)
                boundary += digits[random() % 16];
            return boundary;
        }

        bool appendPart(std::string &body, const std::string &boundary, const Part &part) {
            std::ifstream file(part.file, std::ios::binary);
            if (!file)
                return false;

            body += "--" + boundary + "\r\n";
            body += "Content-Disposition: form-data; name=\"" + part.name + "\"; filename=\"" + part.file.filename().string() + "\"\r\n";
            body += "Content-Type: " + part.contentType + "\r\n\r\n";
            body.append(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            body += "\r\n";
            return true;
        }

        std::string refusal(int status) {
            switch (status) {
                case 403:
                    return "Reports from this connection are blocked.";
                case 413:
                    return "The report is too large to send.";
                case 429:
                    return "Too many reports were sent from this connection. Try again later.";
                case 503:
                    return "Reports are closed at the moment. Try again later.";
                default:
                    return "The report server refused the report (status " + std::to_string(status) + ").";
            }
        }

        UploadResult readAnswer(const net::Response &response) {
            if (!response.error.empty())
                return {{}, "The report server could not be reached (" + response.error + ")."};
            if (response.status < 200 || response.status > 299)
                return {{}, refusal(response.status)};

            const nlohmann::json answer = nlohmann::json::parse(response.body, nullptr, false);
            if (!answer.is_object() || !answer.contains("id") || !answer["id"].is_string() || answer["id"].get_ref<const std::string &>().empty())
                return {{}, "The report server sent an answer the game does not understand."};
            return {answer["id"].get<std::string>(), {}};
        }
    }

    UploadResult upload(const std::vector<Part> &parts, const net::Progress &progress) {
        if (!net::canUpload())
            return {{}, "This version of the game cannot send reports."};

        const std::string boundary = newBoundary();
        std::string body;
        for (const Part &part: parts) {
            if (!appendPart(body, boundary, part))
                return {{}, "Could not read " + part.file.filename().string() + "."};
        }
        body += "--" + boundary + "--\r\n";
        return readAnswer(net::upload(std::string(baseUrl) + reportsPath, "multipart/form-data; boundary=" + boundary, body, progress));
    }
}
