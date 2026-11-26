if(DEFINED ENV{DEVKITPRO})
    set(DEVKITPRO "$ENV{DEVKITPRO}")
else()
    set(DEVKITPRO "/opt/devkitpro")
endif()

if(NOT CMAKE_TOOLCHAIN_FILE)
    if(NOT EXISTS "${DEVKITPRO}/cmake/Switch.cmake")
        message(FATAL_ERROR
            "BUILD_SWITCH needs the devkitPro Switch toolchain, but "
            "${DEVKITPRO}/cmake/Switch.cmake does not exist. "
            "Install devkitA64 with the switch-dev group or set DEVKITPRO.")
    endif()
    set(CMAKE_TOOLCHAIN_FILE "${DEVKITPRO}/cmake/Switch.cmake"
        CACHE FILEPATH "devkitPro Switch toolchain")
endif()

set(NX_DEKO3D_ROOT "${DEVKITPRO}/libnx" CACHE PATH "Prefix that holds deko3d")

set(RAINFALL_SWITCH_BUILD ON CACHE BOOL "" FORCE)
set(COURAGE_DEV_MENU OFF CACHE BOOL "" FORCE)
set(USE_TRACY OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ZSTD_MULTITHREAD_SUPPORT OFF CACHE BOOL "" FORCE)
