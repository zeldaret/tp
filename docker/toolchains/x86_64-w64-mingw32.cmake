set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(MINGW_PREFIX x86_64-w64-mingw32)

set(CMAKE_C_COMPILER   ${MINGW_PREFIX}-clang)
set(CMAKE_CXX_COMPILER ${MINGW_PREFIX}-clang++)
set(CMAKE_RC_COMPILER  ${MINGW_PREFIX}-windres)

set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-static")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-static")

list(APPEND CMAKE_FIND_ROOT_PATH /usr/${MINGW_PREFIX} /opt/llvm-mingw/${MINGW_PREFIX})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(ENV{PKG_CONFIG_LIBDIR} "/opt/llvm-mingw/${MINGW_PREFIX}/lib/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "/opt/llvm-mingw/${MINGW_PREFIX}")

set(PC_32BIT OFF CACHE BOOL "Build 32-bit" FORCE)

# DXC paths for Windows cross-compile (pre-populated to bypass find_package root-path restrictions)
set(DirectXShaderCompiler_INCLUDE_PATH "/opt/dxc/windows/inc" CACHE PATH "")
set(DirectXShaderCompiler_dxcompiler_BINARY "/opt/dxc/windows/bin/x64/dxcompiler.dll" CACHE FILEPATH "")
set(DirectXShaderCompiler_dxcompiler_LIBRARY "/opt/dxc/windows/lib/x64/dxcompiler.lib" CACHE FILEPATH "")
set(DirectXShaderCompiler_dxil_BINARY "/opt/dxc/windows/bin/x64/dxil.dll" CACHE FILEPATH "")
