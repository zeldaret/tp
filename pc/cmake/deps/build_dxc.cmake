# =============================================================================
#
# build_dxc.cmake
#
# =============================================================================

if(TARGET DirectXShaderCompiler::dxcompiler)
    return()
endif()

set(_dxc_src "${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall/external/SDL_shadercross/external/DirectXShaderCompiler")

if(NOT EXISTS "${_dxc_src}/CMakeLists.txt")
    message(STATUS "DirectXShaderCompiler submodule not found at ${_dxc_src}; skipping DXC build.")
    return()
endif()

# Clear cached probe paths that no longer exist.
foreach(_var DirectXShaderCompiler_INCLUDE_PATH
             DirectXShaderCompiler_dxcompiler_LIBRARY
             DirectXShaderCompiler_dxil_LIBRARY)
    if(${_var} AND NOT EXISTS "${${_var}}")
        unset(${_var} CACHE)
    endif()
endforeach()

# On non-Windows, check for a system-installed DXC first (e.g. Vulkan SDK).
if(NOT WIN32)
    set(_vulkan_dxc_hints "")
    if(APPLE)
        file(GLOB _vulkan_sdks "$ENV{HOME}/VulkanSDK/*")
        if(_vulkan_sdks)
            list(SORT _vulkan_sdks ORDER DESCENDING)
            list(GET _vulkan_sdks 0 _latest_vulkan)
            list(APPEND _vulkan_dxc_hints "${_latest_vulkan}/macOS/lib")
            set(_vulkan_dxc_inc_hint "${_latest_vulkan}/macOS/include")
        endif()
    endif()

    find_path(DirectXShaderCompiler_INCLUDE_PATH
        NAMES dxcapi.h
        PATH_SUFFIXES dxc include/dxc
        HINTS "${_vulkan_dxc_inc_hint}")
    find_library(DirectXShaderCompiler_dxcompiler_LIBRARY
        NAMES dxcompiler
        HINTS "${CMAKE_BINARY_DIR}" ${_vulkan_dxc_hints})
    find_library(DirectXShaderCompiler_dxil_LIBRARY
        NAMES dxil
        HINTS "${CMAKE_BINARY_DIR}" ${_vulkan_dxc_hints})

    # Some Apple SDKs bundle dxcompiler but not a separate dxil.
    if(APPLE AND DirectXShaderCompiler_dxcompiler_LIBRARY AND NOT DirectXShaderCompiler_dxil_LIBRARY)
        set(DirectXShaderCompiler_dxil_LIBRARY "${DirectXShaderCompiler_dxcompiler_LIBRARY}")
    endif()

    if(DirectXShaderCompiler_INCLUDE_PATH
            AND DirectXShaderCompiler_dxcompiler_LIBRARY
            AND DirectXShaderCompiler_dxil_LIBRARY)
        message(STATUS "DirectXShaderCompiler found on system: ${DirectXShaderCompiler_dxcompiler_LIBRARY}")
        add_library(DirectXShaderCompiler::dxcompiler SHARED IMPORTED GLOBAL)
        set_target_properties(DirectXShaderCompiler::dxcompiler PROPERTIES
            IMPORTED_LOCATION "${DirectXShaderCompiler_dxcompiler_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${DirectXShaderCompiler_INCLUDE_PATH}")
        add_library(DirectXShaderCompiler::dxil SHARED IMPORTED GLOBAL)
        set_target_properties(DirectXShaderCompiler::dxil PROPERTIES
            IMPORTED_LOCATION "${DirectXShaderCompiler_dxil_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${DirectXShaderCompiler_INCLUDE_PATH}")
        set(DirectXShaderCompiler_INCLUDE_PATH       "${DirectXShaderCompiler_INCLUDE_PATH}"       CACHE PATH     "" FORCE)
        set(DirectXShaderCompiler_dxcompiler_LIBRARY "${DirectXShaderCompiler_dxcompiler_LIBRARY}" CACHE FILEPATH "" FORCE)
        set(DirectXShaderCompiler_dxil_LIBRARY       "${DirectXShaderCompiler_dxil_LIBRARY}"       CACHE FILEPATH "" FORCE)
        return()
    endif()
endif()

if(WIN32)
    find_path(DirectXShaderCompiler_INCLUDE_PATH
        NAMES dxcapi.h
        PATH_SUFFIXES directx-dxc include/directx-dxc dxc include/dxc include)
    find_library(DirectXShaderCompiler_dxcompiler_LIBRARY NAMES dxcompiler)
    find_file(_pikmin_dxc_compiler_dll NAMES dxcompiler.dll PATH_SUFFIXES bin)
    find_file(_pikmin_dxc_dxil_dll NAMES dxil.dll PATH_SUFFIXES bin)
    if(DirectXShaderCompiler_INCLUDE_PATH
            AND DirectXShaderCompiler_dxcompiler_LIBRARY
            AND _pikmin_dxc_compiler_dll)
        message(STATUS "DirectXShaderCompiler: using prebuilt DXC ${_pikmin_dxc_compiler_dll}")
        add_library(DirectXShaderCompiler::dxcompiler SHARED IMPORTED GLOBAL)
        set_target_properties(DirectXShaderCompiler::dxcompiler PROPERTIES
            IMPORTED_LOCATION "${_pikmin_dxc_compiler_dll}"
            IMPORTED_IMPLIB "${DirectXShaderCompiler_dxcompiler_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${DirectXShaderCompiler_INCLUDE_PATH}")
        if(_pikmin_dxc_dxil_dll)
            add_library(DirectXShaderCompiler::dxil SHARED IMPORTED GLOBAL)
            set_target_properties(DirectXShaderCompiler::dxil PROPERTIES
                IMPORTED_LOCATION "${_pikmin_dxc_dxil_dll}"
                INTERFACE_INCLUDE_DIRECTORIES "${DirectXShaderCompiler_INCLUDE_PATH}")
        endif()
        set(DirectXShaderCompiler_INCLUDE_PATH       "${DirectXShaderCompiler_INCLUDE_PATH}"       CACHE PATH     "" FORCE)
        set(DirectXShaderCompiler_dxcompiler_LIBRARY "${DirectXShaderCompiler_dxcompiler_LIBRARY}" CACHE FILEPATH "" FORCE)
        set(DirectXShaderCompiler_dxil_LIBRARY       "${_pikmin_dxc_compiler_dll}"                 CACHE FILEPATH "" FORCE)
        return()
    endif()
    message(STATUS "DirectXShaderCompiler: no prebuilt DXC found on Windows; building from vendored submodule")
endif()

message(STATUS "DirectXShaderCompiler: building from vendored submodule at ${_dxc_src}")

# Patch CMP0051 (removed in CMake 4.x). Apply once per source tree.
set(_dxc_cmakelists "${_dxc_src}/CMakeLists.txt")
set(_dxc_patch_stamp "${CMAKE_BINARY_DIR}/.pikmin_cmp0051_patched")
if(EXISTS "${_dxc_cmakelists}" AND NOT EXISTS "${_dxc_patch_stamp}")
    file(READ "${_dxc_cmakelists}" _dxc_text)
    string(REPLACE
        "cmake_policy(SET CMP0051 OLD)"
        "# cmake_policy(SET CMP0051 OLD)  # removed: CMake 4.0+ dropped CMP0051"
        _dxc_text_new "${_dxc_text}")
    if(NOT _dxc_text STREQUAL _dxc_text_new)
        file(WRITE "${_dxc_cmakelists}" "${_dxc_text_new}")
        message(STATUS "Patched DXC CMakeLists.txt (CMP0051 compat)")
    endif()
    file(TOUCH "${_dxc_patch_stamp}")
endif()

# DXC build flags.
set(HLSL_DISABLE_SOURCE_GENERATION ON CACHE BOOL "" FORCE)
set(HLSL_COPY_GENERATED_SOURCES OFF CACHE BOOL "" FORCE)
set(HLSL_ENABLE_DEBUG_ITERATORS OFF CACHE BOOL "" FORCE)
set(DXC_COVERAGE                OFF CACHE BOOL "" FORCE)
set(LLVM_ENABLE_WERROR          OFF CACHE BOOL "" FORCE)
set(LLVM_INCLUDE_TESTS          OFF CACHE BOOL "" FORCE)
set(LLVM_INCLUDE_DOCS           OFF CACHE BOOL "" FORCE)
set(LLVM_INCLUDE_EXAMPLES       OFF CACHE BOOL "" FORCE)
set(CLANG_INCLUDE_TESTS         OFF CACHE BOOL "" FORCE)
set(CLANG_INCLUDE_DOCS          OFF CACHE BOOL "" FORCE)
set(HLSL_INCLUDE_TESTS          OFF CACHE BOOL "" FORCE)
set(CLANG_FORMAT_EXE ""             CACHE FILEPATH "" FORCE)

# DXC (LLVM) requires BUILD_SHARED_LIBS=OFF.
set(_pikmin_saved_shared "${BUILD_SHARED_LIBS}")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

include("${_dxc_src}/cmake/caches/PredefinedParams.cmake")
set(HLSL_INCLUDE_TESTS OFF CACHE BOOL "" FORCE)   # PredefinedParams may re-enable this

add_subdirectory("${_dxc_src}" "${CMAKE_BINARY_DIR}/_deps/directxshadercompiler-build")

set(BUILD_SHARED_LIBS "${_pikmin_saved_shared}" CACHE BOOL "" FORCE)

if(NOT TARGET dxcompiler)
    message(FATAL_ERROR "DirectXShaderCompiler did not produce a 'dxcompiler' target.")
endif()

# Wrap real DXC targets as IMPORTED SHARED so SDL_shadercross's export() succeeds.
set(_dxc_build_bin "${CMAKE_BINARY_DIR}/_deps/directxshadercompiler-build/bin")
set(_dxc_build_lib "${CMAKE_BINARY_DIR}/_deps/directxshadercompiler-build/lib")

if(WIN32)
    set(_dxc_compiler_so  "${_dxc_build_bin}/dxcompiler.dll")
    set(_dxc_compiler_imp "${_dxc_build_lib}/dxcompiler.lib")
    set(_dxc_dxil_so      "${_dxc_build_bin}/dxil.dll")
    set(_dxc_dxil_imp     "${_dxc_build_lib}/dxil.lib")
elseif(APPLE)
    set(_dxc_compiler_so  "${_dxc_build_lib}/libdxcompiler.dylib")
    set(_dxc_dxil_so      "${_dxc_build_lib}/libdxil.dylib")
else()
    set(_dxc_compiler_so  "${_dxc_build_lib}/libdxcompiler.so")
    set(_dxc_dxil_so      "${_dxc_build_lib}/libdxil.so")
endif()

function(_pikmin_wrap_dxc alias real dll implib incdir)
    if(NOT TARGET ${real})
        return()
    endif()
    add_library(${alias} SHARED IMPORTED GLOBAL)
    set_target_properties(${alias} PROPERTIES
        IMPORTED_LOCATION "${dll}"
        INTERFACE_INCLUDE_DIRECTORIES "${incdir}")
    if(WIN32 AND implib)
        set_target_properties(${alias} PROPERTIES IMPORTED_IMPLIB "${implib}")
    endif()
    add_dependencies(${alias} ${real})
endfunction()

set(_dxc_inc "${_dxc_src}/include/dxc")
_pikmin_wrap_dxc(DirectXShaderCompiler::dxcompiler dxcompiler "${_dxc_compiler_so}" "${_dxc_compiler_imp}" "${_dxc_inc}")
if(TARGET dxildll)
    _pikmin_wrap_dxc(DirectXShaderCompiler::dxil dxildll "${_dxc_dxil_so}" "${_dxc_dxil_imp}" "${_dxc_inc}")
elseif(TARGET dxil)
    _pikmin_wrap_dxc(DirectXShaderCompiler::dxil dxil "${_dxc_dxil_so}" "${_dxc_dxil_imp}" "${_dxc_inc}")
endif()

set(DirectXShaderCompiler_INCLUDE_PATH       "${_dxc_inc}"          CACHE PATH     "" FORCE)
set(DirectXShaderCompiler_dxcompiler_LIBRARY "${_dxc_compiler_so}"  CACHE FILEPATH "" FORCE)
set(DirectXShaderCompiler_dxil_LIBRARY       "${_dxc_dxil_so}"      CACHE FILEPATH "" FORCE)
