#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace cr::texpack {

void init();
void shutdown();
void rescan();

bool isEnabled();
void setEnabled(bool enabled);

unsigned int getPackCount();
unsigned int getTextureCount();
const char* getPackName(unsigned int index);
bool isPackEnabled(unsigned int index);
void setPackEnabled(std::string_view packName, bool enabled);
void movePack(std::string_view packName, unsigned int index);
struct PackLabel {
    std::string name;
    std::string path;
};
PackLabel describePack(std::string_view packName);
const char* getRootDir();
std::filesystem::path previewPath(std::string_view packName);

}  // namespace cr::texpack
