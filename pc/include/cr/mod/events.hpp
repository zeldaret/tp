#ifndef CR_MOD_EVENTS_HPP
#define CR_MOD_EVENTS_HPP

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cr::mod::events {
    struct Field {
        std::string key;
        std::variant<double, bool, std::string> value;
    };

    using Payload = std::vector<Field>;

    void attach();

    void fire(std::string_view name, const Payload *payload);

    void firePreFrame(float dt);

    void firePostFrame();

    void pollGameState();

    bool sceneLoaded();

    void releaseMod(std::string_view modId);

    void reset();
}

#endif
