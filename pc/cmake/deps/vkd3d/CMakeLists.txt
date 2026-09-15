cmake_minimum_required(VERSION 3.20)
project(vkd3d-shader C)

# Download vkd3d 1.14 release tarball
include(FetchContent)
FetchContent_Declare(vkd3d_src
    URL https://dl.winehq.org/vkd3d/source/vkd3d-1.14.tar.xz
    URL_HASH SHA256=c94015d59ebe8ae72c4d802af5ca1517d9744548842a4e776534612a8d905485
)
FetchContent_MakeAvailable(vkd3d_src)

set(VKD3D_ROOT "${vkd3d_src_SOURCE_DIR}")
set(VKD3D_SHADER_DIR "${VKD3D_ROOT}/libs/vkd3d-shader")
set(VKD3D_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${VKD3D_GEN_DIR}")

# macOS ships bison 2.3 which is too old — prefer homebrew/macports bison 3+
find_program(BISON_EXE bison PATHS /opt/homebrew/opt/bison/bin /usr/local/opt/bison/bin NO_DEFAULT_PATH)
if(NOT BISON_EXE)
    find_program(BISON_EXE bison)
endif()
find_program(FLEX_EXE flex)

if(NOT BISON_EXE OR NOT FLEX_EXE)
    message(FATAL_ERROR "bison 3+ and flex are required. brew install bison")
endif()

execute_process(COMMAND ${BISON_EXE} --version OUTPUT_VARIABLE _bison_ver)
string(REGEX MATCH "[0-9]+\\.[0-9]+" _bison_ver "${_bison_ver}")
if(_bison_ver VERSION_LESS "3.0")
    message(FATAL_ERROR "bison 3+ required (found ${_bison_ver}). brew install bison")
endif()

# Generate parsers/lexers into build dir
execute_process(COMMAND ${BISON_EXE} -d -o "${VKD3D_GEN_DIR}/hlsl.tab.c" "${VKD3D_SHADER_DIR}/hlsl.y" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${BISON_EXE} -d -o "${VKD3D_GEN_DIR}/preproc.tab.c" "${VKD3D_SHADER_DIR}/preproc.y" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${FLEX_EXE} -o "${VKD3D_GEN_DIR}/hlsl.yy.c" "${VKD3D_SHADER_DIR}/hlsl.l" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${FLEX_EXE} -o "${VKD3D_GEN_DIR}/preproc.yy.c" "${VKD3D_SHADER_DIR}/preproc.l" COMMAND_ERROR_IS_FATAL ANY)

set(SPIRV_HEADERS_DIR "" CACHE PATH "Path to SPIRV-Headers include dir")

set(VKD3D_COMMON_SOURCES
    ${VKD3D_ROOT}/libs/vkd3d-common/blob.c
    ${VKD3D_ROOT}/libs/vkd3d-common/debug.c
    ${VKD3D_ROOT}/libs/vkd3d-common/error.c
    ${VKD3D_ROOT}/libs/vkd3d-common/memory.c
    ${VKD3D_ROOT}/libs/vkd3d-common/utf8.c
)

set(VKD3D_SHADER_SOURCES
    ${VKD3D_ROOT}/libs/vkd3d-shader/checksum.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/d3d_asm.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/d3dbc.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/dxbc.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/dxil.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/fx.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/glsl.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/hlsl.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/hlsl_codegen.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/hlsl_constant_ops.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/ir.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/msl.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/spirv.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/tpf.c
    ${VKD3D_ROOT}/libs/vkd3d-shader/vkd3d_shader_main.c
    # Generated parser files (bison/flex)
    ${VKD3D_GEN_DIR}/hlsl.tab.c
    ${VKD3D_GEN_DIR}/hlsl.yy.c
    ${VKD3D_GEN_DIR}/preproc.tab.c
    ${VKD3D_GEN_DIR}/preproc.yy.c
)

add_library(vkd3d_shader STATIC
    ${VKD3D_COMMON_SOURCES}
    ${VKD3D_SHADER_SOURCES}
)

target_include_directories(vkd3d_shader PUBLIC
    ${VKD3D_ROOT}/include
    ${VKD3D_ROOT}/include/private
)

target_include_directories(vkd3d_shader PRIVATE
    ${VKD3D_GEN_DIR}
    ${VKD3D_ROOT}/libs/vkd3d-shader
)

if(SPIRV_HEADERS_DIR)
    target_include_directories(vkd3d_shader PRIVATE ${SPIRV_HEADERS_DIR})
endif()

set(VULKAN_HEADERS_DIR "" CACHE PATH "Path to Vulkan headers")
if(VULKAN_HEADERS_DIR)
    target_include_directories(vkd3d_shader PRIVATE ${VULKAN_HEADERS_DIR})
endif()

target_include_directories(vkd3d_shader PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/vkd3d_version.h
"#pragma once\n#define VKD3D_VERSION \"1.14\"\n")

file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/config.h
"#pragma once
#define PACKAGE_VERSION \"1.14\"
#define VKD3D_VCS_ID \"\"
#define HAVE_PTHREAD_H 1
#define HAVE_PTHREAD_THREADID_NP 1
#define HAVE_SYNC_ADD_AND_FETCH 1
#define HAVE_SYNC_BOOL_COMPARE_AND_SWAP 1
#define HAVE_SYNC_SUB_AND_FETCH 1
#define HAVE_SPIRV_UNIFIED1_SPIRV_H 1
#define HAVE_SPIRV_UNIFIED1_GLSL_STD_450_H 1
#define SONAME_LIBVKD3D_UTILS \"libvkd3d-utils.1.dylib\"
")

target_compile_definitions(vkd3d_shader PRIVATE HAVE_CONFIG_H=1 _GNU_SOURCE)
target_compile_options(vkd3d_shader PRIVATE -w)
