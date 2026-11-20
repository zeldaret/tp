#ifndef CR_MOD_API_AUDIO_HPP
#define CR_MOD_API_AUDIO_HPP

#include "cr/mod/module.hpp"

#include <cstdint>
#include <string_view>

struct lua_State;

namespace cr::mod::api {

class AudioManager : public IModModule {
public:
    static AudioManager &instance();

    int play(const char *path, float volume, bool loop);
    void stop(int handle);
    void setVolume(int handle, float volume);
    bool isPlaying(int handle) const;
    void stopAll();
    void releaseMod(std::string_view modId);
    void shutdown();
    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }

private:
    AudioManager() = default;
};

int openCourageAudio(lua_State *L);

} // namespace cr::mod::api

#endif // CR_MOD_API_AUDIO_HPP

