if(NOT CR_UI_CREACT)
    return()
endif()

set(CREACT_DIR "" CACHE PATH
    "Path to a local creact checkout to build instead of the pinned release")
if(NOT CREACT_DIR AND DEFINED ENV{CREACT_DIR})
    set(CREACT_DIR "$ENV{CREACT_DIR}")
endif()
if(CREACT_DIR)
    set(CPM_creact_SOURCE "${CREACT_DIR}")
endif()

set(CREACT_NX_DIR "" CACHE PATH
    "Path to a local creact-deko3d checkout to build instead of the pinned commit")
if(NOT CREACT_NX_DIR AND DEFINED ENV{CREACT_NX_DIR})
    set(CREACT_NX_DIR "$ENV{CREACT_NX_DIR}")
endif()
if(CREACT_NX_DIR)
    set(CPM_creact_nx_SOURCE "${CREACT_NX_DIR}")
endif()

set(_rainfall_glad_include "${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall/external/glad/include")
if(EXISTS "${_rainfall_glad_include}/glad/glad.h")
    set(CREACT_GLAD_INCLUDE_DIR "${_rainfall_glad_include}" CACHE PATH
        "Directory containing glad/glad.h for the OpenGL backend" FORCE)
endif()

set(CR_UI_CREACT_SHADER_DIR "" CACHE PATH
    "Prebuilt creact shader blobs, staged when shadercross cannot compile them here")

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_cr_dxc_arch "x64")
else()
    set(_cr_dxc_arch "x86")
endif()
set(_cr_spirv_dxc "")
if(CR_DXC_RUNTIME_DLL AND EXISTS "${CR_DXC_RUNTIME_DLL}")
    set(_cr_spirv_dxc "${CR_DXC_RUNTIME_DLL}")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/dxc/${_cr_dxc_arch}/dxcompiler.dll")
    set(_cr_spirv_dxc "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/dxc/${_cr_dxc_arch}/dxcompiler.dll")
elseif(DEFINED ENV{VULKAN_SDK} AND EXISTS "$ENV{VULKAN_SDK}/Bin/dxcompiler.dll")
    set(_cr_spirv_dxc "$ENV{VULKAN_SDK}/Bin/dxcompiler.dll")
endif()

set(CR_HOST_SHADERCROSS "" CACHE FILEPATH
    "Prebuilt shadercross CLI that runs on the build host, for cross builds")

if(CR_HOST_SHADERCROSS)
    if(NOT EXISTS "${CR_HOST_SHADERCROSS}")
        message(FATAL_ERROR "courage: CR_HOST_SHADERCROSS=${CR_HOST_SHADERCROSS} does not exist")
    endif()
    set(CREACT_SHADERCROSS_EXE "${CR_HOST_SHADERCROSS}" CACHE STRING
        "SDL3 shadercross CLI used to compile creact's shaders" FORCE)
    if(WIN32)
        # DXBC needs D3DCompile, which a non-Windows host doesn't have
        set(CREACT_SHADER_FORMATS SPIRV DXIL CACHE STRING "" FORCE)
    elseif(ANDROID)
        set(CREACT_SHADER_FORMATS SPIRV CACHE STRING "" FORCE)
    endif()
elseif(TARGET shadercross AND (_cr_spirv_dxc OR NOT WIN32))
    set(CREACT_SHADERCROSS_EXE "$<TARGET_FILE:shadercross>" CACHE STRING
        "SDL3 shadercross CLI used to compile creact's shaders" FORCE)
else()
    unset(CREACT_SHADERCROSS_EXE CACHE)
    if(NOT CR_UI_CREACT_SHADER_DIR AND NOT BUILD_SWITCH)
        message(WARNING
            "courage: no SPIR-V capable dxcompiler.dll, "
            "Install the Vulkan SDK, drop a SPIR-V capable dxcompiler.dll in "
            "pc/thirdparty/dxc/${_cr_dxc_arch}/, pass "
            "-DCR_UI_CREACT_SHADER_DIR=<dir of prebuilt blobs>, or run with "
            "--backend opengl, which compiles its shaders at runtime.")
    endif()
endif()

if(BUILD_SWITCH)
    set(CREACT_BACKEND_SDL3GPU OFF CACHE BOOL "" FORCE)
    set(CREACT_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
else()
    set(CREACT_BACKEND_SDL3GPU ON  CACHE BOOL "" FORCE)
    if(TARGET glad)
        set(CREACT_BACKEND_OPENGL ON  CACHE BOOL "" FORCE)
    else()
        set(CREACT_BACKEND_OPENGL OFF CACHE BOOL "" FORCE)
    endif()
endif()
set(CREACT_BUILD_TESTS     OFF CACHE BOOL "" FORCE)

CPMAddPackage(
    NAME creact
    GITHUB_REPOSITORY getcreact/Creact
    GIT_TAG 60aa65277d47bcf4d00c72b9112e69ae2024bb43
    EXCLUDE_FROM_ALL YES
)

set(_creact_shader_owner creact)
if(BUILD_SWITCH)
    CPMAddPackage(
        NAME creact_nx
        GITHUB_REPOSITORY Linifadomra/creact-deko3d
        GIT_TAG 9fa33aceced942bba40609701d79b4248acf712c
        EXCLUDE_FROM_ALL YES
    )
    set(_creact_shader_owner creact_nx)
endif()

if(RAINFALL_USE_GLES3)
    target_compile_definitions(creact_render PRIVATE RAINFALL_USE_GLES3=1)
    target_compile_definitions(creact_texture_resolver PRIVATE RAINFALL_USE_GLES3=1)
endif()

if(TARGET creact_shaders AND TARGET shadercross AND NOT CR_HOST_SHADERCROSS)
    add_dependencies(creact_shaders shadercross)
    if(_cr_spirv_dxc)
        add_custom_target(cr_stage_dxc_for_shadercross
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_cr_spirv_dxc}" "$<TARGET_FILE_DIR:shadercross>"
            DEPENDS shadercross
            COMMENT "courage: staging a SPIR-V capable dxcompiler.dll next to shadercross"
            VERBATIM)
        add_dependencies(creact_shaders cr_stage_dxc_for_shadercross)
    endif()
endif()

set(CREACT_SHADER_TARGET "${_creact_shader_owner}_shaders")
if(TARGET ${CREACT_SHADER_TARGET})
    get_target_property(_creact_shader_dir ${_creact_shader_owner} CREACT_COMPILED_SHADERS_DIR)
    get_target_property(CREACT_SHADER_FILES ${_creact_shader_owner} CREACT_COMPILED_SHADERS)
    set(CREACT_STAGED_SHADER_DIR "${_creact_shader_dir}"
        CACHE INTERNAL "Where creact writes its compiled shader blobs")
else()
    set(CREACT_STAGED_SHADER_DIR "${CR_UI_CREACT_SHADER_DIR}"
        CACHE INTERNAL "Where creact's shader blobs come from")
endif()

message(STATUS "courage: creact = ${creact_SOURCE_DIR}")

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/creact_ui.cmake)
