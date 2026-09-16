#pragma once

extern "C" {

void Android_TouchOverlay_Install(void);
void Android_TouchOverlay_Shutdown(void);
void Android_TouchOverlay_SetVisible(bool visible);
void Android_TouchOverlay_SetState(int state);
int  Android_TouchOverlay_GetState(void);
bool Android_TouchOverlay_IsVisible(void);
void Android_TouchOverlay_SetUserForced(int forced);
int  Android_TouchOverlay_GetUserForced(void);
void Android_TouchOverlay_ToggleUserForced(void);

}
