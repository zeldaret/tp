#pragma once

namespace cr::texpack {

void init();
void shutdown();
void rescan();

bool isEnabled();
void setEnabled(bool enabled);

unsigned int getPackCount();
unsigned int getTextureCount();
const char* getPackName(unsigned int index);
const char* getRootDir();

}  // namespace cr::texpack
