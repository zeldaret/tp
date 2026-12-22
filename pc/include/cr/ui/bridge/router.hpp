#ifndef CR_UI_BRIDGE_ROUTER_HPP
#define CR_UI_BRIDGE_ROUTER_HPP

#include <creact/creact.hpp>

#include <nlohmann/json_fwd.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace cr::ui::bridge {
    class Module;

    class Router : public creact::IBridgeRouter {
    public:
        Router();

        ~Router() override;

        Router(const Router &) = delete;

        Router &operator=(const Router &) = delete;

        void attach(creact::Host *host);

        void tick(float dt);

        bool capturingInput() const;

        void cancelCapture();

        bool holdsSticks() const;

        void pushEvent(const std::string &json);

        void onDispatch(std::string_view json) override;

        void onQuery(std::string name, std::string payload,
                     std::function<void(bool, std::string)> done) override;

    private:
        creact::Host *host_ = nullptr;
        std::vector<std::unique_ptr<Module>> modules_;
        std::unordered_map<std::string, std::function<void(const nlohmann::json &)>> handlers_;
        std::unordered_map<std::string, std::function<nlohmann::json(const nlohmann::json &)>> answers_;
    };
} // namespace cr::ui::bridge

#endif
