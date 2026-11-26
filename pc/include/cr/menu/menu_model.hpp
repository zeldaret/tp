#pragma once

#ifndef D_MENU_SETTINGS_DATA_H
#define D_MENU_SETTINGS_DATA_H

#include "cr/core/settings/catalog.hpp"

constexpr int MENU_VISIBLE_SLOTS = 6;
constexpr int MENU_JUMP_SIZE     = MENU_VISIBLE_SLOTS;

struct NavFrame {
    const std::vector<MenuItem>* categoryList = nullptr;
    int categoryIdx  = -1;
    int cursorSlot   = 0;
    int scrollOffset = 0;
    const char* headerLabel = "Settings";
};

#endif