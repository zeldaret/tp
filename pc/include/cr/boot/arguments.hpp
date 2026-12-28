
#include <string>

namespace cr::args {

    struct Config {
        std::string backend = "";
        std::string assets_root = "";
        std::string disc_location = "";
        std::string link = "";
    };

    Config parse(int& argc, char** argv);

    std::string crashReportName(int argc, char** argv);
}
