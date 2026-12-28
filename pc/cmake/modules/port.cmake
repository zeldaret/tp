# =============================================================================
# PC Port Shims / Code
# =============================================================================

file(GLOB_RECURSE PORT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_windows\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_posix\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_desktop\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_linux\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_apple\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_ios\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_android\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/asset_source_desktop\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/asset_source_android\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform/common/sdl\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform/common/(signal_crash|system_facts)\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform_switch\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/asset_source_switch\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/input/platform/switch\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/ui_audio_switch\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/net/((transport|sha256)_(windows|posix)|upload_(transport|android|unavailable))\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/updater/install_(windows|manual)\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/modbrowser/instance_(windows|posix)\\.cpp$")

if(NOT CR_UI_CREACT)
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/src/ui/")
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/src/(net|updater|modbrowser|report)/")
elseif(WIN32)
    list(APPEND PORT_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/transport_windows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/sha256_windows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_transport.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/updater/install_windows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/modbrowser/instance_windows.cpp")
else()
    list(APPEND PORT_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/transport_posix.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/net/sha256_posix.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/updater/install_manual.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/modbrowser/instance_posix.cpp")
    if(CMAKE_SYSTEM_NAME STREQUAL "Android")
        list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_android.cpp")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_apple.mm")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_transport.cpp")
    else()
        list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_unavailable.cpp")
    endif()
endif()

if(NOT PC_MOD)
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/src/mod/")
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/src/modbrowser/")
    list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/texture_pack.cpp")
endif()

set(CR_PLATFORM_IMPL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/impl")
set(CR_ASSET_IMPL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/core/boot/assets/impl")

if(NOT BUILD_SWITCH)
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_desktop.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/sdl.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/system_facts.cpp")
endif()

if(BUILD_SWITCH)
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/input/platform/sdl\\.cpp$")
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_switch.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_switch.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/core/input/platform/switch.cpp")
    if(CR_UI_CREACT)
        list(FILTER PORT_SOURCES EXCLUDE REGEX "/ui/ui_audio\\.cpp$")
        list(APPEND PORT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/ui_audio_switch.cpp")
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_posix.cpp"
        "${CR_PLATFORM_IMPL_DIR}/platform_android.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/signal_crash.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_android.cpp")
elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    enable_language(OBJC)
    enable_language(OBJCXX)
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_posix.cpp"
        "${CR_PLATFORM_IMPL_DIR}/platform_apple.cpp"
        "${CR_PLATFORM_IMPL_DIR}/platform_ios.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_ios.mm")
    set_source_files_properties("${CR_ASSET_IMPL_DIR}/asset_source_ios.mm"
        PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
elseif(WIN32)
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_windows.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_desktop.cpp")
elseif(APPLE)
    enable_language(OBJCXX)
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/net/upload_apple.mm"
        PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_posix.cpp"
        "${CR_PLATFORM_IMPL_DIR}/platform_apple.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/signal_crash.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_desktop.cpp")
else()
    list(APPEND PORT_SOURCES
        "${CR_PLATFORM_IMPL_DIR}/platform_posix.cpp"
        "${CR_PLATFORM_IMPL_DIR}/platform_linux.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/signal_crash.cpp"
        "${CR_ASSET_IMPL_DIR}/asset_source_desktop.cpp")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/window_icon.cmake)
endif()
