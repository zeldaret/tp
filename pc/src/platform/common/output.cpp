#include "cr/platform/common/output.hpp"

#if !defined(_WIN32) && !defined(__SWITCH__)
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace cr::platform::common {
    void Output::number(std::int64_t value) {
        char digits[24];
        std::size_t start = sizeof(digits);
        std::uint64_t rest = value < 0 ? 0 - static_cast<std::uint64_t>(value) : static_cast<std::uint64_t>(value);
        do {
            digits[--start] = static_cast<char>('0' + rest % 10);
            rest /= 10;
        } while (rest > 0);
        if (value < 0)
            digits[--start] = '-';
        put(std::string_view(digits + start, sizeof(digits) - start));
    }

    void Output::hex(std::uint64_t value, int digits) {
        char text[16];
        int start = 16;
        while (start > 0 && (value > 0 || 16 - start < digits)) {
            text[--start] = "0123456789ABCDEF"[value & 0xF];
            value >>= 4;
        }
        put(std::string_view(text + start, static_cast<std::size_t>(16 - start)));
    }

    void FileOutput::put(std::string_view text) {
        std::fwrite(text.data(), 1, text.size(), file_);
    }

#if !defined(_WIN32) && !defined(__SWITCH__)
    DescriptorOutput::DescriptorOutput(const char *path) : descriptor_(open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600)) {}

    DescriptorOutput::~DescriptorOutput() {
        flush();
        if (descriptor_ >= 0)
            close(descriptor_);
    }

    void DescriptorOutput::put(std::string_view text) {
        for (const char character: text) {
            if (used_ == sizeof(buffer_))
                flush();
            buffer_[used_++] = character;
        }
    }

    void DescriptorOutput::flush() {
        std::size_t written = 0;
        while (descriptor_ >= 0 && written < used_) {
            const ssize_t count = write(descriptor_, buffer_ + written, used_ - written);
            if (count > 0)
                written += static_cast<std::size_t>(count);
            else if (count == 0 || errno != EINTR)
                break;
        }
        used_ = 0;
    }
#endif
}
