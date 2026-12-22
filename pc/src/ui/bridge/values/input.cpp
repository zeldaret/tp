#include "cr/ui/bridge/module.hpp"

#include "cr/core/config/config.hpp"
#include "cr/core/input/setup.hpp"
#include "cr/ui/overlay.hpp"

#if PLATFORM_ANDROID
#include "cr/input/touch/touch_overlay_android.hpp"
#endif

#include <rainfall/input/backend/input_backend.h>
#include <rainfall/input/gamepad.h>
#ifndef __SWITCH__
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_stdinc.h>
#include <rainfall/input/input.hpp>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace cr::ui::bridge {
    namespace {
        constexpr float kControllerToastSeconds = 3.6f;
        constexpr float kStickSteps = 100.0f;
        constexpr int kStickAxes = 4;
        constexpr float kPadPollSeconds = 0.5f;

        const char *bindingName(int action, int slot) {
            const char *name = InputConfig::getBindingDisplayName(Config::input.bindings[action][slot]);
            return name ? name : "";
        }

        Json padList() {
            Json devices = Json::array();
            Json slots = Json::array();
#ifndef __SWITCH__
            int count = 0;
            SDL_JoystickID *ids = SDL_GetGamepads(&count);
            for (int i = 0; ids && i < count; ++i) {
                const char *name = SDL_GetGamepadNameForID(ids[i]);
                devices.push_back({{"id", ids[i]}, {"name", name ? name : "Unknown Controller"}});
            }
            SDL_free(ids);

            for (int slot = 0; slot < rainfall::input::kMaxGamepads; ++slot)
                slots.push_back(rainfall::input::gamepadIdForSlot(slot));
#endif
            return {{"devices", devices}, {"slots", slots}};
        }

        class InputValues final : public Module {
        public:
            InputValues() {
                answer("input/bindings", &InputValues::bindings);
                answer("input/controller", &InputValues::controller);
                answer("input/pads", &InputValues::pads);
                on("input/assign-pad", &InputValues::assignPad);
                on("input/sticks-watch", &InputValues::watchSticks);
                on("input/sticks-test", &InputValues::testSticks);
            }

            void tick(float dt) override {
                emitSticks();
                padPollSeconds_ += dt;
                if (padPollSeconds_ >= kPadPollSeconds) {
                    emitPads();
                    emitPadChanges();
                }
            }

            bool holdsSticks() const override {
                return testingSticks_;
            }

            void cancelCapture() override {
                testingSticks_ = false;
            }

        private:
            void testSticks(const Json &message) {
                testingSticks_ = message.value("active", false);
            }

            static Json pads(const Json &) {
                return padList();
            }

            void assignPad(const Json &message) {
#ifndef __SWITCH__
                const std::uint32_t id = message.value("id", 0u);
                if (id == 0)
                    return;
                rainfall::input::assignGamepadToSlot(id, message.value("slot", -1));
                emitPads();
#else
                (void)message;
#endif
            }

            void emitPads() {
                padPollSeconds_ = 0.0f;
                Json list = padList();
                if (list == sentPads_)
                    return;
                sentPads_ = list;
                list["type"] = "input/pads-changed";
                emit(list);
            }

            static std::vector<std::string> connectedPads() {
                std::vector<std::string> pads;
                for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
#if PLATFORM_ANDROID
                    if (!cr::input::touch::android::IsPhysicalGamepad(device))
                        continue;
#else
                    if (!rainfall::input::gamepadIsConnected(device))
                        continue;
#endif
                    const char *name = rainfall::input::gamepadGetName(device);
                    pads.emplace_back(name ? name : "");
                }
                return pads;
            }

            void emitPadChange(const char *type, const std::string &name, const std::vector<std::string> &pads) {
                overlay().holdOpen(kControllerToastSeconds);
                emit({{"type", type}, {"name", name}, {"current", pads.empty() ? std::string() : pads.front()}});
            }

            void emitPadChanges() {
                std::vector<std::string> pads = connectedPads();
                if (!knownPads_) {
                    knownPads_ = std::move(pads);
                    return;
                }

                std::vector<std::string> removed = *knownPads_;
                std::vector<std::string> added;
                for (const std::string &name: pads) {
                    const auto match = std::find(removed.begin(), removed.end(), name);
                    if (match != removed.end())
                        removed.erase(match);
                    else
                        added.push_back(name);
                }

                for (const std::string &name: removed)
                    emitPadChange("input/controller-disconnected", name, pads);
                for (const std::string &name: added)
                    emitPadChange("input/controller-connected", name, pads);
                knownPads_ = std::move(pads);
            }

            void watchSticks(const Json &message) {
                watchingSticks_ = message.value("active", false);
                sentSticks_.reset();
            }

            void emitSticks() {
                if (!watchingSticks_)
                    return;

                std::array<float, kStickAxes> axes{};
                for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
                    if (!rainfall::input::gamepadIsConnected(device))
                        continue;
                    for (int axis = 0; axis < kStickAxes; ++axis)
                        axes[axis] = std::round(rainfall::input::gamepadAxisValue(device, axis) * kStickSteps) / kStickSteps;
                    break;
                }

                if (sentSticks_ == axes)
                    return;
                sentSticks_ = axes;
                emit({{"type", "input/sticks"}, {"lx", axes[0]}, {"ly", axes[1]}, {"rx", axes[2]}, {"ry", axes[3]}});
            }

            static Json bindings(const Json &) {
                Json list = Json::array();
                for (int action = 0; action < GC_ACTION_COUNT; ++action) {
                    list.push_back({
                        {"action", action},
                        {"label", InputConfig::getActionName(action)},
                        {"keyboard", bindingName(action, 0)},
                        {"gamepad", bindingName(action, 1)},
                    });
                }
                return list;
            }

            static Json controller(const Json &) {
                for (int device = 0; device < rainfall::input::kMaxGamepads; ++device) {
                    if (rainfall::input::gamepadIsConnected(device)) {
                        const char *name = rainfall::input::gamepadGetName(device);
                        return {{"connected", true}, {"name", name ? name : ""}};
                    }
                }
                return {{"connected", false}, {"name", ""}};
            }

            float padPollSeconds_ = 0.0f;
            Json sentPads_;
            bool watchingSticks_ = false;
            bool testingSticks_ = false;
            std::optional<std::array<float, kStickAxes>> sentSticks_;
            std::optional<std::vector<std::string>> knownPads_;
        };

        CR_BRIDGE_MODULE(InputValues)
    } // namespace
} // namespace cr::ui::bridge
