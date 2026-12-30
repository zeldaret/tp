if(NOT WIN32)
    return()
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_cr_dxc_arch "x64")
else()
    set(_cr_dxc_arch "x86")
endif()

if(CR_DXC_RUNTIME_DLL AND NOT EXISTS "${CR_DXC_RUNTIME_DLL}")
    unset(CR_DXC_RUNTIME_DLL CACHE)
endif()

if(NOT CR_DXC_RUNTIME_DLL)
    foreach(_cr_dxc_candidate
            "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/dxc/${_cr_dxc_arch}/dxcompiler.dll"
            "${DirectXShaderCompiler_ROOT}/bin/${_cr_dxc_arch}/dxcompiler.dll"
            "$ENV{VULKAN_SDK}/Bin/dxcompiler.dll")
        if(EXISTS "${_cr_dxc_candidate}")
            set(CR_DXC_RUNTIME_DLL "${_cr_dxc_candidate}" CACHE FILEPATH
                "dxcompiler.dll deployed next to the executable (must support SPIR-V)")
            break()
        endif()
    endforeach()
endif()

if(NOT CR_DXC_RUNTIME_DLL)
    message(WARNING
        "No SPIR-V capable dxcompiler.dll found, so the Vulkan backend cannot compile shaders. "
        "Install the Vulkan SDK or configure with -DCR_DXC_RUNTIME_DLL=<path to dxcompiler.dll>.")
endif()
