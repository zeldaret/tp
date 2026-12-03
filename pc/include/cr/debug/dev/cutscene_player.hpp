#pragma once

#if RAINFALL_DEV_MODE && defined(RAINFALL_HAS_IMGUI)

namespace cr::dev::cutscenes {

void drawPanel(void);
void drawMenuItem(void);
void registerCommands(void);

}

#endif
