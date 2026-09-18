if(CMAKE_SYSTEM_NAME STREQUAL "iOS" OR CMAKE_SYSTEM_NAME STREQUAL "Android")
    set(_cr_mobile_shaders_dir "${CMAKE_CURRENT_LIST_DIR}")
    get_filename_component(_cr_pc_root "${_cr_mobile_shaders_dir}/../.." ABSOLUTE)

    set(_cr_vendored_spirv_headers
        "${_cr_pc_root}/external/rainfall/external/SDL_shadercross/external/SPIRV-Headers/include")

    if(NOT EXISTS "${_cr_vendored_spirv_headers}/spirv/unified1/spirv.h")
        message(FATAL_ERROR
            "SPIRV-Headers not found at ${_cr_vendored_spirv_headers}. "
            "vkd3d_shader requires it. Run: git submodule update --init --recursive"
        )
    endif()

    set(SPIRV_HEADERS_DIR "${_cr_vendored_spirv_headers}" CACHE PATH "" FORCE)

    if(NOT VULKAN_HEADERS_DIR)
        find_path(VULKAN_HEADERS_DIR vulkan/vulkan.h
            PATHS /opt/homebrew/include /usr/local/include /usr/include
            NO_CMAKE_FIND_ROOT_PATH)
    endif()

    add_subdirectory("${_cr_mobile_shaders_dir}/vkd3d" "${CMAKE_BINARY_DIR}/vkd3d")

    set(SDLSHADERCROSS_DXC OFF CACHE BOOL "" FORCE)

    unset(_cr_vendored_spirv_headers)
    unset(_cr_pc_root)
    unset(_cr_mobile_shaders_dir)
endif()
