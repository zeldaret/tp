#ifndef CR_UI_GAME_ASSETS_HPP
#define CR_UI_GAME_ASSETS_HPP

#include <creact/assets.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace cr::ui {
    class GameAssetSource final : public creact::IAssetSource {
    public:
        GameAssetSource(std::filesystem::path root, std::filesystem::path engineRoot);

        bool read(const std::string &relPath, std::vector<std::uint8_t> &out) const override;

        bool exists(const std::string &relPath) const override;

        bool list(const std::string &relDir, std::vector<std::string> &out) const override;

    private:
        std::filesystem::path pathOf(const std::string &relPath) const;

        std::filesystem::path root_;
        std::filesystem::path engineRoot_;
    };
}

#endif
