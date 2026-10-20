#pragma once

class dFile_select_c;

namespace cr::menu::main_menu {

void init(dFile_select_c& rFileSelect);
void shutdown();

void show(dFile_select_c& rFileSelect);
bool hasShown();
bool isOpen();
bool canReturn();
bool isCustomSettings();

void confirm(dFile_select_c& rFileSelect);
void back(dFile_select_c& rFileSelect);

bool updateSettings(dFile_select_c& rFileSelect);
bool isSettingsOpaque();
void drawSettings();
void drawOverlay();

}  // namespace cr::menu::main_menu
