# =============================================================================
# Architecture & Compiler Configuration
# =============================================================================

if(NOT MSVC)
    add_compile_options(-Wno-everything)
endif()

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(ENABLE_SANITIZERS AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" CR_TARGET_ARCH)

if(NOT MSVC AND CR_TARGET_ARCH MATCHES "^(i[3-6]86|x86)$")
    option(PC_32BIT "Build 32-bit" ON)
else()
    option(PC_32BIT "Build 32-bit" OFF)
endif()

if(PC_32BIT AND NOT MSVC)
    if(CR_TARGET_ARCH MATCHES "^(i[3-6]86|x86|x86_64|amd64)$")
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -m32")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -m32")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -m32")
    else()
        message(WARNING
            "PC_32BIT is ON but the target architecture is '${CMAKE_SYSTEM_PROCESSOR}', "
            "which has no -m32 equivalent; ignoring PC_32BIT.")
    endif()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Android" OR (NOT APPLE AND CR_TARGET_ARCH MATCHES "^(arm|aarch64)"))
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-fsigned-char>)
endif()

if(BUILD_SWITCH)
    add_compile_definitions(__SWITCH__)
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(ARCH_BITS 64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(ARCH_BITS 32)
else()
    message(FATAL_ERROR "Unsupported pointer size: ${CMAKE_SIZEOF_VOID_P}")
endif()

message(STATUS "Target architecture: ${CMAKE_SYSTEM_PROCESSOR} (${ARCH_BITS}-bit)")
