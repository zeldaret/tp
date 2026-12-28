#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>

namespace cr::platform::common {
    class Output {
    public:
        virtual void put(std::string_view text) = 0;

        void number(std::int64_t value);

        void hex(std::uint64_t value, int digits = 1);

    protected:
        ~Output() = default;
    };

    class FileOutput final : public Output {
    public:
        explicit FileOutput(FILE *file) : file_(file) {}

        void put(std::string_view text) override;

    private:
        FILE *file_;
    };

#if !defined(_WIN32) && !defined(__SWITCH__)
    class DescriptorOutput final : public Output {
    public:
        explicit DescriptorOutput(const char *path);

        ~DescriptorOutput();

        DescriptorOutput(const DescriptorOutput &) = delete;

        DescriptorOutput &operator=(const DescriptorOutput &) = delete;

        void put(std::string_view text) override;

    private:
        void flush();

        int descriptor_ = -1;
        std::size_t used_ = 0;
        char buffer_[512];
    };
#endif
}
