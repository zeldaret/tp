#ifndef CR_UI_SCREENSHOTS_HPP
#define CR_UI_SCREENSHOTS_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace cr::ui::screenshots {
    inline constexpr std::string_view kPrefix = "screenshots/";

    struct Entry {
        std::string file;
        long long timestamp = 0;
        std::uintmax_t size = 0;
        bool inMenu = true;
    };

    std::filesystem::path folder();

    std::vector<Entry> list();

    bool read(std::string_view path, std::vector<std::uint8_t> &png);

    bool exists(std::string_view path);

    bool remove(std::string_view file);

    void setInMenu(std::string_view file, bool inMenu);

    void store(int width, int height, std::vector<std::uint8_t> rgba);

    void capture();

    std::uint32_t revision();

    std::vector<std::string> takeSaved();
}

#endif
