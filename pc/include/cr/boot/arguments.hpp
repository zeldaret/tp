
#include <string>

namespace cr::args {

    struct Config {
        std::string backend = "";
        std::string assets_root = "";
        std::string disc_location = "";
    };

    Config parse(int& argc, char** argv);
}
