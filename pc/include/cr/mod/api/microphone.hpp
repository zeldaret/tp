#pragma once
#include "cr/mod/module.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

struct lua_State;
struct SDL_Event;

namespace cr::mod::api {

class MicrophoneManager : public IModModule {
public:
    static MicrophoneManager &instance();

    bool init();
    void shutdown();
    std::vector<uint8_t> getNextPacket();
    void handleEvent(const SDL_Event* e);

    int playPacket(int speakerId, const uint8_t* data, int size, float volume = 1.0f);
    void releaseSpeaker(int speakerId);
    void releaseMod(std::string_view modId);

    void onModUnload(std::string_view modId) override { releaseMod(modId); }
    void onShutdown() override { shutdown(); }

private:
    MicrophoneManager() = default;
};

int openCourageMicrophone(lua_State *L);

namespace microphone {

bool init();
void shutdown();
std::vector<uint8_t> getNextPacket();

int playPacket(int speakerId, const uint8_t* data, int size, float volume = 1.0f);
void releaseSpeaker(int speakerId);

} // namespace microphone

} // namespace cr::mod::api
