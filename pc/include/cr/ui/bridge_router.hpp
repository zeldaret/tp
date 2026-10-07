#ifndef CR_UI_BRIDGE_ROUTER_HPP
#define CR_UI_BRIDGE_ROUTER_HPP

#include <creact/creact.hpp>

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace cr::ui {
    class BridgeRouter : public creact::IBridgeRouter {
    public:
        BridgeRouter();

        ~BridgeRouter() override;

        void attach(creact::Host *host);

        void tick(float dt);

        bool capturingInput() const { return rebind_.active; }

        void cancelRebind();

        BridgeRouter(const BridgeRouter &) = delete;

        BridgeRouter &operator=(const BridgeRouter &) = delete;

        void onDispatch(std::string_view json) override;

        void onQuery(std::string name, std::string payload,
                     std::function<void(bool, std::string)> done) override;

    private:
        struct RebindCapture {
            bool active = false;
            int action = 0;
            int slot = 0;
            bool keyboard = true;
            bool gamepad = true;
            float guardSeconds = 0.0f;
            float remainingSeconds = 0.0f;
        };

        struct PendingRespawn {
            bool active = false;
            std::string stage;
            short point = 0;
            signed char room = 0;
            signed char layer = 0;
            float waitedSeconds = 0.0f;
        };

        void startRebind(int action, int slot, std::string_view source);

        void finishRebind(const char *status, const char *displayName = nullptr);

        void tickRebind(float dt);

        void requestRespawn();

        void tickRespawn(float dt);

        void pushEvent(const std::string &json);

        creact::Host *host_ = nullptr;
        int settingsToken_ = 0;
        std::vector<std::string> pendingCatalogEvents_;
        RebindCapture rebind_;
        PendingRespawn respawn_;
    };
} // namespace cr::ui

#endif
