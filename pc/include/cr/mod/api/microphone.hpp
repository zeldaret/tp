#pragma once
#include <cstdint>
#include <vector>

struct lua_State;

namespace cr::mod::api {
int openCourageMicrophone(lua_State *L);
} // namespace cr::mod::api

namespace cr::mod::api::microphone {

bool init();
void shutdown();
std::vector<uint8_t> getNextPacket();

int playPacket(int speakerId, const uint8_t* data, int size, float volume = 1.0f);
void releaseSpeaker(int speakerId);

} // namespace cr::mod::api::microphone
