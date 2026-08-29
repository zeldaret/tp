# =============================================================================
#
# grab_shadercross.cmake
#
# Build SDL_shadercross with the CLI before rainfall. Rainfall turns the CLI
# off when it builds the submodule itself.
#
# =============================================================================

if(TARGET shadercross)
    if(APPLE AND TARGET DirectXShaderCompiler::dxcompiler)
        get_target_property(_dxc_loc DirectXShaderCompiler::dxcompiler IMPORTED_LOCATION)
        if(_dxc_loc)
            get_filename_component(_dxc_dir "${_dxc_loc}" DIRECTORY)
            set_property(TARGET shadercross APPEND PROPERTY BUILD_RPATH "${_dxc_dir}")
        endif()
    endif()
    return()
endif()

# Use the rainfall copy so we get DXC. Skip find_package (vcpkg CLI often has no DXC).
set(CMAKE_DISABLE_FIND_PACKAGE_SDL3_shadercross ON CACHE BOOL "" FORCE)

set(_sx_src "${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall/external/SDL_shadercross")
if(NOT EXISTS "${_sx_src}/CMakeLists.txt")
    message(WARNING "grab_shadercross: SDL_shadercross not found at ${_sx_src}")
    return()
endif()

if(TARGET SDL3_shadercross::SDL3_shadercross-static
        OR TARGET SDL3_shadercross::SDL3_shadercross)
    message(STATUS "SDL_shadercross: library present but no CLI, building CLI from ${_sx_src}")
endif()

message(STATUS "SDL_shadercross: building from rainfall submodule (CLI ON)")

if(NOT TARGET SDL3::Headers AND TARGET SDL3::SDL3)
    add_library(SDL3::Headers IMPORTED INTERFACE)
    get_target_property(_sdl3_incs SDL3::SDL3 INTERFACE_INCLUDE_DIRECTORIES)
    if(_sdl3_incs)
        set_target_properties(SDL3::Headers PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${_sdl3_incs}")
    endif()
endif()

set(SDLSHADERCROSS_SHARED OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_STATIC ON CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)
if(CMAKE_CROSSCOMPILING)
    set(SDLSHADERCROSS_CLI OFF CACHE BOOL "" FORCE)
else()
    set(SDLSHADERCROSS_CLI ON CACHE BOOL "" FORCE)
endif()
set(SDLSHADERCROSS_TESTS OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_INSTALL OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_WERROR OFF CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_VENDORED ON CACHE BOOL "" FORCE)
set(SDLSHADERCROSS_DXC_VENDORED OFF CACHE BOOL "" FORCE)
if(NOT DEFINED SDLSHADERCROSS_DXC)
    set(SDLSHADERCROSS_DXC ON CACHE BOOL "" FORCE)
endif()

add_subdirectory("${_sx_src}" "${CMAKE_BINARY_DIR}/SDL_shadercross" EXCLUDE_FROM_ALL)

# Need dxcompiler on the CLI rpath or it dies at launch on macOS.
if(APPLE AND TARGET shadercross)
    set(_dxc_rpath "")
    if(TARGET DirectXShaderCompiler::dxcompiler)
        get_target_property(_dxc_loc DirectXShaderCompiler::dxcompiler IMPORTED_LOCATION)
        if(_dxc_loc)
            get_filename_component(_dxc_rpath "${_dxc_loc}" DIRECTORY)
        endif()
    endif()
    if(NOT _dxc_rpath AND DirectXShaderCompiler_dxcompiler_LIBRARY)
        get_filename_component(_dxc_rpath "${DirectXShaderCompiler_dxcompiler_LIBRARY}" DIRECTORY)
    endif()
    if(_dxc_rpath)
        set_property(TARGET shadercross APPEND PROPERTY BUILD_RPATH "${_dxc_rpath}")
    endif()
endif()
