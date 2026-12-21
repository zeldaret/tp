#include "cr/freecam/freecam.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/interp/interp.hpp"

#include "rainfall/input/backend/mouse/input_mouse.h"
#include "rainfall/input/input.hpp"
#include "rainfall/input/pad.hpp"

#include "d/actor/d_a_alink.h"
#include "d/d_com_inf_game.h"

#ifndef __SWITCH__
#include <SDL3/SDL_keyboard.h>
#endif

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

        enum class Key { Forward, Back, Left, Right, Rise, Sink, Slow, Faster, Slower, Menu, Freeze, Hud };

        State sState;

        float deadzone(float value) {
            return std::fabs(value) < kStickDeadzone ? 0.0f : value;
        }

        bool keyDown(Key key) {
#ifdef __SWITCH__
            return false;
#else
            const bool *keys = SDL_GetKeyboardState(nullptr);
            if (keys == nullptr) {
                return false;
            }
            switch (key) {
                case Key::Forward: return keys[SDL_SCANCODE_W];
                case Key::Back: return keys[SDL_SCANCODE_S];
                case Key::Left: return keys[SDL_SCANCODE_A];
                case Key::Right: return keys[SDL_SCANCODE_D];
                case Key::Rise: return keys[SDL_SCANCODE_SPACE];
                case Key::Sink: return keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
                case Key::Slow: return keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL];
                case Key::Faster: return keys[SDL_SCANCODE_EQUALS];
                case Key::Slower: return keys[SDL_SCANCODE_MINUS];
                case Key::Menu: return keys[SDL_SCANCODE_TAB];
                case Key::Freeze: return keys[SDL_SCANCODE_F];
                case Key::Hud: return keys[SDL_SCANCODE_H];
            }
            return false;
#endif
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

        cXyz moveDirection(const rainfall::pad::Status &pad) {
            const cXyz ahead = forward();
            const cXyz right = {std::cos(sState.yaw), 0.0f, -std::sin(sState.yaw)};
            const float strafe = (keyDown(Key::Right) ? 1.0f : 0.0f) - (keyDown(Key::Left) ? 1.0f : 0.0f) - deadzone(pad.stickX);
            const float push = (keyDown(Key::Forward) ? 1.0f : 0.0f) - (keyDown(Key::Back) ? 1.0f : 0.0f) + deadzone(pad.stickY);

            float rise = (keyDown(Key::Rise) ? 1.0f : 0.0f) - (keyDown(Key::Sink) ? 1.0f : 0.0f);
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

        void adjustSpeed(float dt) {
            const float step = std::pow(kSpeedStepPerSecond, dt);
            float &speed = Config::freecam.speed.value;
            if (keyDown(Key::Faster)) {
                speed *= step;
            }
            if (keyDown(Key::Slower)) {
                speed /= step;
            }
            speed = std::clamp(speed, kMinSpeed, kMaxSpeed);
        }

        void watchMenuRequest(const rainfall::pad::Status &pad) {
            const bool held = keyDown(Key::Menu) || (pad.button & PAD_BUTTON_LEFT) != 0;
            if (held && !sState.menuKeyHeld) {
                sState.menuRequested = true;
            }
            sState.menuKeyHeld = held;
        }

        void toggleFreeze() {
            const bool held = keyDown(Key::Freeze);
            if (held && !sState.freezeKeyHeld) {
                Config::freecam.freeze_world.value = !Config::freecam.freeze_world.value;
            }
            sState.freezeKeyHeld = held;
        }

        void toggleHud() {
            const bool held = keyDown(Key::Hud);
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

    void requestMenu() {
        if (sState.active) {
            sState.menuRequested = true;
        }
    }

    bool consumeMenuRequest() {
        const bool requested = sState.menuRequested;
        sState.menuRequested = false;
        return requested;
    }

    bool freezesWorld() {
        return sState.active && Config::freecam.freeze_world.value;
    }

    bool freezesActor(const fopAc_ac_c *) {
        return freezesWorld();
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
        toggleHud();
        toggleFreeze();
        watchMenuRequest(pad);
        if (controlling) {
            look(dt, pad);
            adjustSpeed(dt);

            float speed = Config::freecam.speed.value;
            if (keyDown(Key::Slow)) {
                speed *= kSlowFactor;
            }
            if (pad.button & PAD_TRIGGER_Z) {
                speed *= kFastFactor;
            }
            sState.eye += moveDirection(pad) * (speed * dt);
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
