#ifndef CR_UI_UI_AUDIO_HPP
#define CR_UI_UI_AUDIO_HPP

#include <filesystem>
#include <string_view>

namespace cr::ui {
    void playTrack(std::string_view name, const std::filesystem::path &oggPath, float gain, bool loop, float startSeconds);

    void stopTrack(std::string_view name, float fadeSeconds);

    void stopTracks(float fadeSeconds);

    void playSound(const std::filesystem::path &oggPath, float gain);

    void tickAudio(float dt);
} // namespace cr::ui

#endif
