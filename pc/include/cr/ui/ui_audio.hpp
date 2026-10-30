#ifndef CR_UI_UI_AUDIO_HPP
#define CR_UI_UI_AUDIO_HPP

#include <filesystem>

namespace cr::ui {
    void playTrack(const std::filesystem::path &oggPath);

    void stopTrack();
} // namespace cr::ui

#endif
