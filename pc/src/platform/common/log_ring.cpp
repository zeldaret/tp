#include "cr/utility/log_ring.hpp"

#include "cr/platform/common/privacy.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <fstream>

#ifndef __SWITCH__
#include <spdlog/sinks/base_sink.h>

#include <memory>
#include <mutex>
#endif

namespace cr::log_ring {
    namespace {
        constexpr unsigned kLineCount = 512;
        constexpr std::size_t kLineLength = 256;

        char sLines[kLineCount][kLineLength];
        std::atomic<unsigned> sRecorded{0};
        std::ofstream sCopy;

        void readLine(unsigned index, char (&line)[kLineLength]) {
            std::memcpy(line, sLines[index % kLineCount], kLineLength);
            line[kLineLength - 1] = '\0';
        }

        unsigned oldestLine(unsigned recorded) {
            return recorded > kLineCount ? recorded - kLineCount : 0;
        }

#ifndef __SWITCH__
        class RingSink final : public spdlog::sinks::base_sink<std::mutex> {
        public:
            RingSink() {
                set_pattern_("[%H:%M:%S.%e] [%l] [%n] %v");
            }

        protected:
            void sink_it_(const spdlog::details::log_msg &message) override {
                spdlog::memory_buf_t line;
                formatter_->format(message, line);
                const std::string_view text(line.data(), line.size());
                record(text);
                if (sCopy.is_open())
                    sCopy << platform::common::privacy::redact(text) << std::flush;
            }

            void flush_() override {}
        };
#endif
    }

    void record(std::string_view line) {
        while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
            line.remove_suffix(1);
        if (line.empty())
            return;

        char *target = sLines[sRecorded.fetch_add(1) % kLineCount];
        const std::size_t length = std::min(line.size(), kLineLength - 1);
        std::memcpy(target, line.data(), length);
        target[length] = '\0';
    }

    void copyTo(const std::filesystem::path &file) {
        sCopy.open(file, std::ios::binary | std::ios::trunc);
    }

    std::string text() {
        std::string all;
        const unsigned recorded = sRecorded.load();
        for (unsigned index = oldestLine(recorded); index < recorded; ++index) {
            char line[kLineLength];
            readLine(index, line);
            all += platform::common::privacy::redact(line);
            all += '\n';
        }
        return all;
    }

    void write(platform::common::Output &output) {
        const unsigned recorded = sRecorded.load();
        for (unsigned index = oldestLine(recorded); index < recorded; ++index) {
            char line[kLineLength];
            readLine(index, line);
            platform::common::privacy::writeRedacted(output, line);
            output.put("\n");
        }
    }

#ifndef __SWITCH__
    spdlog::sink_ptr sink() {
        static const spdlog::sink_ptr ring = std::make_shared<RingSink>();
        return ring;
    }
#endif
}
