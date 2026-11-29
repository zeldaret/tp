#include "cr/freecam/freecam.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/interp/interp.hpp"

#include "rainfall/input/backend/mouse/input_mouse.h"
#include "rainfall/input/input.hpp"
#include "rainfall/input/pad.hpp"

#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>

namespace cr::freecam {
    namespace {
        constexpr float kMinSpeed = 10.0f;
        constexpr float kMaxSpeed = 2000.0f;
        constexpr float kSpeedStepPerSecond = 2.0f;
        constexpr float kSlowFactor = 0.1f;
        constexpr float kFastFactor = 3.0f;
        constexpr float kMouseRadiansPerPixel = 0.003f;
        constexpr float kStickRadiansPerSecond = 2.2f;
        constexpr float kStickDeadzone = 0.15f;
        constexpr float kTriggerDeadzone = 40.0f;
        constexpr float kMaxPitch = 1.5f;
        constexpr float kMaxFrameSeconds = 0.25f;
        constexpr float kLookDistance = 100.0f;
        constexpr int kPad = 0;

        struct State {
            bool active = false;
            float yaw = 0.0f;
            float pitch = 0.0f;
            cXyz eye = {0.0f, 0.0f, 0.0f};
            bool hudKeyHeld = false;
            bool menuKeyHeld = false;
            bool freezeKeyHeld = false;
            bool menuRequested = false;
        };

        State sState;

        float deadzone(float value) {
            return std::fabs(value) < kStickDeadzone ? 0.0f : value;
        }

        bool keyDown(const bool *keys, SDL_Scancode key) {
            return keys != nullptr && keys[key];
        }

        cXyz forward() {
            const float cosPitch = std::cos(sState.pitch);
            return {std::sin(sState.yaw) * cosPitch, std::sin(sState.pitch), std::cos(sState.yaw) * cosPitch};
        }

        void startFromGameCamera() {
            camera_process_class *camera = dComIfGp_getCamera(0);
            if (camera == nullptr) {
                return;
            }
            const lookat_class &lookat = camera->view.lookat;
            const cXyz direction = lookat.center - lookat.eye;
            sState.eye = lookat.eye;
            sState.yaw = std::atan2(direction.x, direction.z);
            sState.pitch = std::atan2(direction.y, std::hypot(direction.x, direction.z));
        }

        bool playerHurt() {
            const auto *player = static_cast<daAlink_c *>(dComIfGp_getPlayer(0));
            if (player == nullptr || !Config::freecam.exit_on_damage.value) {
                return false;
            }
            const u16 proc = player->mProcID;
            return proc == daAlink_c::PROC_DAMAGE || proc == daAlink_c::PROC_SWIM_DAMAGE || proc == daAlink_c::PROC_HORSE_DAMAGE;
        }

        void look(float dt, const rainfall::pad::Status &pad) {
            float mouseX = 0.0f;
            float mouseY = 0.0f;
            rainfall::input::getMouseDelta(&mouseX, &mouseY);
            if (!(rainfall::input::isMouseModeEnabled() || rainfall::input::isMouseButtonDown(rainfall::input::kMouseButtonRight))) {
                mouseX = 0.0f;
                mouseY = 0.0f;
            }
            const float turn = Config::freecam.look_speed.value;
            const float flip = Config::freecam.invert_y.value ? -1.0f : 1.0f;
            sState.yaw += (mouseX * kMouseRadiansPerPixel - deadzone(pad.substickX) * kStickRadiansPerSecond * dt) * turn;
            sState.pitch += (mouseY * kMouseRadiansPerPixel + deadzone(pad.substickY) * kStickRadiansPerSecond * dt) * turn * flip;
            sState.pitch = std::clamp(sState.pitch, -kMaxPitch, kMaxPitch);
        }

        cXyz moveDirection(const bool *keys, const rainfall::pad::Status &pad) {
            const cXyz ahead = forward();
            const cXyz right = {std::cos(sState.yaw), 0.0f, -std::sin(sState.yaw)};
            const float strafe = (keyDown(keys, SDL_SCANCODE_D) ? 1.0f : 0.0f) - (keyDown(keys, SDL_SCANCODE_A) ? 1.0f : 0.0f) - deadzone(pad.stickX);
            const float push = (keyDown(keys, SDL_SCANCODE_W) ? 1.0f : 0.0f) - (keyDown(keys, SDL_SCANCODE_S) ? 1.0f : 0.0f) + deadzone(pad.stickY);

            float rise = (keyDown(keys, SDL_SCANCODE_SPACE) ? 1.0f : 0.0f) - ((keyDown(keys, SDL_SCANCODE_LSHIFT) || keyDown(keys, SDL_SCANCODE_RSHIFT)) ? 1.0f : 0.0f);
            if (pad.triggerR > kTriggerDeadzone) {
                rise += pad.triggerR / 255.0f;
            }
            if (pad.triggerL > kTriggerDeadzone) {
                rise -= pad.triggerL / 255.0f;
            }

            cXyz move = ahead * push + right * strafe;
            move.y += rise;
            const float length = move.abs();
            return length > 1.0f ? move / length : move;
        }

        void adjustSpeed(float dt, const bool *keys) {
            const float step = std::pow(kSpeedStepPerSecond, dt);
            float &speed = Config::freecam.speed.value;
            if (keyDown(keys, SDL_SCANCODE_EQUALS)) {
                speed *= step;
            }
            if (keyDown(keys, SDL_SCANCODE_MINUS)) {
                speed /= step;
            }
            speed = std::clamp(speed, kMinSpeed, kMaxSpeed);
        }

        void watchMenuRequest(const bool *keys, const rainfall::pad::Status &pad) {
            const bool held = keyDown(keys, SDL_SCANCODE_TAB) || (pad.button & PAD_BUTTON_LEFT) != 0;
            if (held && !sState.menuKeyHeld) {
                sState.menuRequested = true;
            }
            sState.menuKeyHeld = held;
        }

        void toggleFreeze(const bool *keys) {
            const bool held = keyDown(keys, SDL_SCANCODE_F);
            if (held && !sState.freezeKeyHeld) {
                Config::freecam.freeze_world.value = !Config::freecam.freeze_world.value;
            }
            sState.freezeKeyHeld = held;
        }

        void toggleHud(const bool *keys) {
            const bool held = keyDown(keys, SDL_SCANCODE_H);
            if (held && !sState.hudKeyHeld) {
                Config::freecam.hide_hud.value = !Config::freecam.hide_hud.value;
            }
            sState.hudKeyHeld = held;
        }
    }

    void enable() {
        if (sState.active || dComIfGp_getPlayer(0) == nullptr) {
            return;
        }
        startFromGameCamera();
        sState.active = true;
        input::SetGameInputBlocked(input::InputBlocker::Freecam, true);
    }

    void disable() {
        if (!sState.active) {
            return;
        }
        sState.active = false;
        sState.menuRequested = false;
        input::SetGameInputBlocked(input::InputBlocker::Freecam, false);
        input::SetMaskedButtons(0);
    }

    void setEnabled(bool enabled) {
        enabled ? enable() : disable();
    }

    bool active() {
        return sState.active;
    }

    Position position() {
        return {sState.eye.x, sState.eye.y, sState.eye.z};
    }

    bool consumeMenuRequest() {
        const bool requested = sState.menuRequested;
        sState.menuRequested = false;
        return requested;
    }

    bool freezesActor(const fopAc_ac_c *) {
        return sState.active && Config::freecam.freeze_world.value;
    }

    bool drivesPlayerControls() {
        return sState.active && !Config::freecam.control_camera.value;
    }

    short viewAngleY() {
        return static_cast<short>(sState.yaw * (32768.0f / 3.14159265f));
    }

    bool hidesHud() {
        return sState.active && Config::freecam.hide_hud.value;
    }

    void update(float dt) {
        if (!sState.active) {
            return;
        }
        if (dComIfGp_getPlayer(0) == nullptr || playerHurt()) {
            disable();
            return;
        }
        const bool controlling = Config::freecam.control_camera.value;
        input::SetGameInputBlocked(input::InputBlocker::Freecam, controlling);
        input::SetMaskedButtons(controlling ? 0 : PAD_BUTTON_LEFT);
        if (input::IsGameInputBlockedBy(input::InputBlocker::Menu)) {
            return;
        }

        dt = std::min(dt, kMaxFrameSeconds);
        rainfall::pad::Status pad = {};
        input::ReadRawPad(kPad, &pad);
        const bool *keys = SDL_GetKeyboardState(nullptr);

        toggleHud(keys);
        toggleFreeze(keys);
        watchMenuRequest(keys, pad);
        if (controlling) {
            look(dt, pad);
            adjustSpeed(dt, keys);

            float speed = Config::freecam.speed.value;
            if (keyDown(keys, SDL_SCANCODE_LCTRL) || keyDown(keys, SDL_SCANCODE_RCTRL)) {
                speed *= kSlowFactor;
            }
            if (pad.button & PAD_TRIGGER_Z) {
                speed *= kFastFactor;
            }
            sState.eye += moveDirection(keys, pad) * (speed * dt);
        }
    }

    void apply(view_class &view) {
        if (!sState.active) {
            return;
        }
        view.lookat.eye = sState.eye;
        view.lookat.center = sState.eye + forward() * kLookDistance;
        view.lookat.up = cXyz(0.0f, 1.0f, 0.0f);
        view.bank = 0;
    }
}
