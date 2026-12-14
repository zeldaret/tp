#pragma once

namespace cr::input::touch::android {

    void Install();
    void Shutdown();
    void SetVisible(bool visible);
    void SetState(int state);
    int  GetState();
    bool IsVisible();
    void SetUserForced(int forced);
    int  GetUserForced();
    void ToggleUserForced();
    bool IsPhysicalGamepad(int device);
    void Update();

}
