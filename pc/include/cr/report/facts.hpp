#ifndef CR_REPORT_FACTS_HPP
#define CR_REPORT_FACTS_HPP

#include <nlohmann/json.hpp>

#include <string>

namespace cr::report::facts {
    void start();

    void stop();

    void track(bool gameRunning);

    nlohmann::json mods();

    std::string settings();
}

#endif
