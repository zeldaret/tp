set(CPM_SOURCE_CACHE "${CMAKE_BINARY_DIR}/cpm-cache" CACHE PATH "CPM source cache")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/CPM.cmake")

if(NOT COMMAND CPMAddPackage)
    message(FATAL_ERROR
        "CPM.cmake was included, but CPMAddPackage was not defined. "
        "Check cmake/deps/CPM.cmake."
    )
endif()

function(grab_dep pkg_name repo tag use_config)
    if(use_config)
        find_package(${pkg_name} CONFIG QUIET)
    else()
        find_package(${pkg_name} QUIET)
    endif()
    if(NOT ${pkg_name}_FOUND)
        message(STATUS "${pkg_name} was not found via find_package() and we must grab it locally (via CPM).")
        CPMAddPackage(
            NAME ${pkg_name}
            GITHUB_REPOSITORY ${repo}
            GIT_TAG ${tag}
        )
    endif()
endfunction()

set(CONFLUENCE_DOL_YAML OFF CACHE BOOL "" FORCE)
CPMAddPackage(
    NAME Confluence
    GIT_REPOSITORY https://github.com/Linifadomra/Confluence
    GIT_TAG a7f6fc07ceb76b88f9297dcbcc79c8b9c475418b
)

if(TARGET confluence AND NOT TARGET Confluence::confluence)
    add_library(Confluence::confluence ALIAS confluence)
endif()

set(Confluence_FOUND TRUE CACHE BOOL "" FORCE)

if(CR_UI_CREACT OR CR_MODDING)
    CPMAddPackage(
        NAME nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        DOWNLOAD_ONLY YES
    )
endif()
CPMAddPackage(
    NAME Reservoir
    GIT_REPOSITORY https://github.com/Linifadomra/Reservoir
    GIT_TAG 5114aa570ba4f63ae671e5d13229bbedac0fcd55
)
if(BUILD_SWITCH)
    target_compile_definitions(Reservoir PRIVATE _DEFAULT_SOURCE)
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

unset(ZLIB_CONF_WRITTEN CACHE)
if(NOT TARGET ZLIB::ZLIB)
    grab_dep(
        ZLIB
        madler/zlib
        v1.3.2
        FALSE
    )
endif()

CPMAddPackage(
    NAME zstd
    GIT_REPOSITORY https://github.com/facebook/zstd
    GIT_TAG v1.5.6
    SOURCE_SUBDIR build/cmake
    OPTIONS
        "ZSTD_BUILD_PROGRAMS OFF"
        "ZSTD_BUILD_TESTS OFF"
        "ZSTD_BUILD_SHARED OFF"
        "ZSTD_BUILD_STATIC ON"
        "ZSTD_LEGACY_SUPPORT OFF"
)

if(zstd_ADDED)
    set(ZSTD_INCLUDE_DIRS "${zstd_SOURCE_DIR}/lib" CACHE PATH "" FORCE)
    set(ZSTD_LIBRARIES libzstd_static CACHE STRING "" FORCE)
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/siphon")

if(NOT CMAKE_SYSTEM_NAME MATCHES "^(iOS|Android)$" AND NOT BUILD_SWITCH)
    find_package(SDL3 CONFIG QUIET)
endif()

if(APPLE)
    if(EXISTS "/opt/homebrew/lib/cmake/SDL3/SDL3Config.cmake")
        set(SDL3_DIR "/opt/homebrew/lib/cmake/SDL3" CACHE PATH "Homebrew SDL3" FORCE)
        find_package(SDL3 CONFIG QUIET)
    endif()
endif()

if(NOT SDL3_FOUND AND NOT BUILD_SWITCH)
    message(STATUS "SDL3 not found via find_package; fetching it locally (via CPM).")
    if(CMAKE_SYSTEM_NAME STREQUAL "Android")
        CPMAddPackage(
            NAME SDL3
            GITHUB_REPOSITORY libsdl-org/SDL
            GIT_TAG release-3.4.20
            PATCH_COMMAND ${CMAKE_COMMAND} -DSDL3_SOURCE_DIR=<SOURCE_DIR> -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/patches/sdl3_vulkan_maintenance1.cmake"
        )
    else()
        CPMAddPackage(
            NAME SDL3
            GITHUB_REPOSITORY libsdl-org/SDL
            GIT_TAG release-3.4.20
        )
    endif()
endif()

if(CMAKE_SYSTEM_NAME MATCHES "^(iOS|Android)$")
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(RAINFALL_SHADERCROSS_CLI OFF CACHE BOOL "" FORCE)
    set(SDLSHADERCROSS_DXC OFF CACHE BOOL "" FORCE)
else()
    set(RAINFALL_SHADERCROSS_CLI ON CACHE BOOL "" FORCE)
endif()

set(RAINFALL_POST_PROCESSING OFF CACHE BOOL "" FORCE)

set(RAINFALL_INCLUDE_AUDIO ON CACHE BOOL "" FORCE)
set(RAINFALL_INCLUDE_MOVIE ON CACHE BOOL "" FORCE)
set(RAINFALL_HOST_USES_SSYSTEM ON CACHE BOOL "" FORCE)
set(RAINFALL_HOST_USES_JSYSTEM ON CACHE BOOL "" FORCE)

set(RAINFALL_USE_INICPP ON CACHE BOOL "" FORCE)

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND CMAKE_CROSSCOMPILING)
    set(SDLSHADERCROSS_DXC_VENDORED OFF CACHE BOOL "" FORCE)
endif()

# NOTE: this was fixed in SPIRV-Tools issue #6805 , we just need to wait for the bump in SDL shadercross
set(SPIRV_WERROR OFF CACHE BOOL "" FORCE)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/mobile_shaders.cmake")

include(CMakeDependentOption)
cmake_dependent_option(COURAGE_DEV_MENU "Enable ImGui dev menu" ON "NOT CMAKE_BUILD_TYPE STREQUAL Release" OFF)
set(RAINFALL_DEV_MODE ${COURAGE_DEV_MENU} CACHE BOOL "" FORCE)
set(RAINFALL_DEV_IMGUI ${COURAGE_DEV_MENU} CACHE BOOL "" FORCE)

if(NOT CMAKE_SYSTEM_NAME MATCHES "^(iOS|Android)$" AND NOT BUILD_SWITCH)
    set(RAINFALL_INCLUDE_EXTRAS ON CACHE BOOL "" FORCE)
    set(RAINFALL_EXTRAS_DISCORD_RPC ON CACHE BOOL "" FORCE)
    set(CR_DISCORD_RPC ON)
endif()

if(BUILD_SWITCH)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/uam-nx" "${CMAKE_BINARY_DIR}/uam-nx")
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall")

target_include_directories(rainfall PUBLIC
    "${GAME_ROOT}/libs/JSystem/include"
    "${GAME_ROOT}/include"
)

target_compile_definitions(rainfall PUBLIC 
    PLATFORM_PC=1 
    $<$<BOOL:${GAME_DEBUG}>:DEBUG=1>
)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    cmake_policy(SET CMP0079 NEW)
    target_compile_definitions(rainfall PUBLIC PLATFORM_IOS=1)
    target_link_libraries(rainfall PUBLIC vkd3d_shader)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
    cmake_policy(SET CMP0079 NEW)
    target_compile_definitions(rainfall PUBLIC PLATFORM_ANDROID=1)
    target_link_libraries(rainfall PUBLIC vkd3d_shader SPIRV-Tools-opt SPIRV-Tools-static)
endif()

if(USE_TRACY)
    set(TRACY_ENABLE ON CACHE BOOL "" FORCE)
    CPMAddPackage("gh:wolfpld/tracy#1690ac0d9d262b4bcfa6006824bedbf367f6cb0b")
endif()

if(NOT BUILD_SWITCH)
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "" FORCE)
        set(_courage_saved_bsl "${BUILD_SHARED_LIBS}")
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    endif()
    grab_dep(spdlog gabime/spdlog v1.17.0 TRUE)
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(BUILD_SHARED_LIBS "${_courage_saved_bsl}" CACHE BOOL "" FORCE)
        unset(_courage_saved_bsl)
    endif()
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/gcesfa")

if(NOT TARGET fmt::fmt)
    grab_dep(
        fmt
        fmtlib/fmt
        12.1.0
        FALSE
    )
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/dxc.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/creact.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/modding.cmake)

if(CR_UI_CREACT)
    if(NOT TARGET miniz)
        CPMAddPackage(
            NAME miniz
            GITHUB_REPOSITORY richgel999/miniz
            GIT_TAG 3.0.2
            OPTIONS
                "BUILD_EXAMPLES OFF"
                "BUILD_FUZZERS OFF"
                "BUILD_TESTS OFF"
                "INSTALL_PROJECT OFF"
        )
    endif()
    target_link_libraries(courage PRIVATE miniz)

    CPMAddPackage(
        NAME qrcodegen
        GITHUB_REPOSITORY nayuki/QR-Code-generator
        GIT_TAG v1.8.0
        DOWNLOAD_ONLY YES
    )
    add_library(qrcodegen STATIC "${qrcodegen_SOURCE_DIR}/cpp/qrcodegen.cpp")
    target_include_directories(qrcodegen PUBLIC "${qrcodegen_SOURCE_DIR}/cpp")
    target_link_libraries(courage PRIVATE qrcodegen)

    if(WIN32)
        target_link_libraries(courage PRIVATE winhttp bcrypt)
    else()
        find_package(OpenSSL)
        if(OpenSSL_FOUND)
            CPMAddPackage(
                NAME httplib
                GITHUB_REPOSITORY yhirose/cpp-httplib
                VERSION 0.18.3
                DOWNLOAD_ONLY YES
            )
            target_include_directories(courage PRIVATE ${httplib_SOURCE_DIR})
            target_compile_definitions(courage PRIVATE CR_HTTPS=1 CPPHTTPLIB_OPENSSL_SUPPORT)
            target_link_libraries(courage PRIVATE OpenSSL::SSL OpenSSL::Crypto)
        else()
            message(STATUS "OpenSSL not found, update checks are disabled in this build")
        endif()
    endif()
endif()
