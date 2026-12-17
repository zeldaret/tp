set(CR_WINDOW_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/linux/window_icon.bmp")
set(CR_WINDOW_ICON_SOURCE "${CMAKE_BINARY_DIR}/generated/embedded_window_icon.cpp")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CR_WINDOW_ICON}")
file(READ "${CR_WINDOW_ICON}" CR_WINDOW_ICON_HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," CR_WINDOW_ICON_BYTES "${CR_WINDOW_ICON_HEX}")

file(GENERATE OUTPUT "${CR_WINDOW_ICON_SOURCE}" CONTENT
"#include \"cr/platform/common/embedded_window_icon.hpp\"

namespace cr::platform::common {

static const unsigned char kWindowIcon[] = {${CR_WINDOW_ICON_BYTES}};

std::span<const unsigned char> embeddedWindowIcon() {
    return kWindowIcon;
}

}
")

list(APPEND PORT_SOURCES "${CR_WINDOW_ICON_SOURCE}")
