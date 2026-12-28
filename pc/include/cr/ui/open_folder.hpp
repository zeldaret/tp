#ifndef CR_UI_OPEN_FOLDER_HPP
#define CR_UI_OPEN_FOLDER_HPP

#include <filesystem>
#include <string>

namespace cr::ui {
    void openUrl(const std::string &url);

    void openFolder(const std::filesystem::path &folder);
}

#endif
