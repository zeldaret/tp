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
list(FILTER PORT_SOURCES EXCLUDE REGEX "/asset_source_desktop\\.cpp$")
list(FILTER PORT_SOURCES EXCLUDE REGEX "/platform/common/sdl\\.cpp$")

if(NOT CR_UI_CREACT)
    list(FILTER PORT_SOURCES EXCLUDE REGEX "/src/ui/")
endif()

if(WIN32)
    list(APPEND PORT_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/impl/platform_windows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/impl/platform_desktop.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/core/boot/assets/impl/asset_source_desktop.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/sdl.cpp")
else()
    list(APPEND PORT_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/impl/platform_posix.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/impl/platform_desktop.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/core/boot/assets/impl/asset_source_desktop.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/common/sdl.cpp")
endif()
