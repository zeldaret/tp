cmake_minimum_required(VERSION 3.13)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Enable compile_commands.json generation" FORCE)

option(BUILD_SWITCH "Build the Nintendo Switch homebrew target (NRO, deko3d)" OFF)
if(BUILD_SWITCH)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/setup/switch.cmake)
endif()

project(CourageReborn VERSION 1.0.0 LANGUAGES C CXX)

if(POLICY CMP0112)
    cmake_policy(SET CMP0112 NEW)
endif()

if(CMAKE_SYSTEM_NAME MATCHES "^(Darwin|iOS)$" AND NOT CMAKE_HOST_APPLE)
    set(CMAKE_SHARED_LIBRARY_RUNTIME_C_FLAG "-Wl,-rpath,")
    set(CMAKE_SHARED_LIBRARY_RUNTIME_CXX_FLAG "-Wl,-rpath,")
    enable_language(OBJC)
    enable_language(OBJCXX)
endif()

set(GAME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

# =============================================================================
# Options
# =============================================================================

option(USE_CPM "Fallback to CPM if a dependency isn't found" ON)
option(USE_TRACY "Enable Tracy profiler (requires having Tracy installed)" OFF)
option(GAME_DEBUG "Enable the original game's debug functionality" OFF)
option(HEAP_ANALYSIS "Enable heap-analysis (debug memory issues)" OFF)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(CR_UI_CREACT "Build the creact React UI overlay" ON)

option(PC_MOD "Build the Augment and Petrichor modding runtime" ON)
option(CR_AUGMENT_MANIFEST "Generate augment.bin next to the executable after every link (needs Python libclang and llvm-pdbutil)" OFF)
if(BUILD_SWITCH)
    set(PC_MOD OFF CACHE BOOL "Build the Augment and Petrichor modding runtime" FORCE)
endif()

# =============================================================================
# Sanitizers (Undefined Behavior & Addresses)
# =============================================================================

if(ENABLE_ASAN OR ENABLE_UBSAN)
    add_library(sanitizers INTERFACE)

    if(ENABLE_ASAN)
        target_compile_options(sanitizers INTERFACE
            -fsanitize=address
            -fno-omit-frame-pointer
        )
        target_link_options(sanitizers INTERFACE
            -fsanitize=address
        )
    endif()

    if(ENABLE_UBSAN)
        target_compile_options(sanitizers INTERFACE
            -fsanitize=undefined
        )
        target_link_options(sanitizers INTERFACE
            -fsanitize=undefined
        )
    endif()
endif()

# =============================================================================
# Source Files
# =============================================================================

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/game.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/port.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/blo_patches.cmake)

# Route position matrix throught the frame interpolator, couldnt think of something cleaner
# MSVC does some weird stuff so we do this
set(_pos_mtx_sources
    d_error_msg d_ovlp_fade2 d_ovlp_fade3 d_home_button d_map_path_dmap d_bg_parts d_particle d_model
    d_menu_fmap_map d_map_path d_kankyo_rain d_menu_window d_gameover d_a_mant d_a_player d_a_movie_player
    d_a_mirror d_a_obj_fchain d_a_obj_flag2 d_a_obj_wchain d_a_obj_flag3 d_a_alink d_a_grass m_Do_graphic m_Do_ext)
list(JOIN _pos_mtx_sources "|" _pos_mtx_pattern)
foreach(_src ${GAME_SOURCES})
    if(MSVC)
        if(_src MATCHES "/(${_pos_mtx_pattern})\\.cpp$")
            set_source_files_properties(${_src} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
            set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS /FIcr/interp/pos_mtx_redirect.hpp)
        endif()
    elseif(NOT _src MATCHES "libs/JSystem|d_drawlist\\.cpp")
        set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS -include cr/interp/pos_mtx_redirect.hpp)
    endif()
endforeach()

# =============================================================================
# Target - Executable & App Bundle
# =============================================================================

set(APP_NAME "Courage Reborn" CACHE STRING "Application display name")
set(APP_VERSION "${PROJECT_VERSION}")
set(MAC_BUNDLE_ID "org.linifadomra.courage_reborn" CACHE STRING
    "macOS bundle identifier for the app bundle (must match SDL_SetAppMetadata)")

if(ANDROID)
    add_library(courage SHARED ${GAME_SOURCES} ${PORT_SOURCES})
    set_target_properties(courage PROPERTIES OUTPUT_NAME "CourageReborn")
    target_link_libraries(courage PRIVATE android log)
elseif(APPLE)
    if(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM)
        set(IOS_CODE_SIGN_IDENTITY "Apple Development")
        set(IOS_DEVELOPMENT_TEAM "${CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM}")
    else()
        set(IOS_CODE_SIGN_IDENTITY "-")
        set(IOS_DEVELOPMENT_TEAM "")
    endif()

    set(CR_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in")
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT CMAKE_GENERATOR STREQUAL "Xcode")
        set(_cr_ios_plist_keys "\t<key>MinimumOSVersion</key>\n\t<string>15.0</string>\n\t<key>CFBundleSupportedPlatforms</key>\n\t<array>\n\t\t<string>iPhoneOS</string>\n\t</array>\n\t<key>UIDeviceFamily</key>\n\t<array>\n\t\t<integer>1</integer>\n\t\t<integer>2</integer>\n\t</array>\n")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in")
        file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in" _cr_plist)
        string(REGEX REPLACE "</dict>[ \t\r\n]*</plist>" "${_cr_ios_plist_keys}</dict>\n</plist>\n" _cr_plist "${_cr_plist}")
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/Info.ios.plist.in" "${_cr_plist}")
        set(CR_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.ios.plist.in")
    endif()

    add_executable(courage MACOSX_BUNDLE ${GAME_SOURCES} ${PORT_SOURCES})
    set_target_properties(courage PROPERTIES
        OUTPUT_NAME "CourageReborn"
        MACOSX_BUNDLE_INFO_PLIST "${CR_INFO_PLIST}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${MAC_BUNDLE_ID}"
        MACOSX_BUNDLE_BUNDLE_NAME "${APP_NAME}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${APP_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${APP_VERSION}"
        MACOSX_BUNDLE_EXECUTABLE_NAME "CourageReborn"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${MAC_BUNDLE_ID}"
        XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        XCODE_ATTRIBUTE_MARKETING_VERSION "${APP_VERSION}"
        XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "1"
        XCODE_ATTRIBUTE_SUPPORTS_MACCATALYST "NO"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${IOS_CODE_SIGN_IDENTITY}"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${IOS_DEVELOPMENT_TEAM}"
    )

    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(CR_IOS_ICONS
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ios/AppIcon60x60@2x.png"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ios/AppIcon60x60@3x.png"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ios/AppIcon76x76@2x~ipad.png"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ios/AppIcon83.5x83.5@2x~ipad.png")
        add_custom_command(TARGET courage POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CR_IOS_ICONS} "$<TARGET_BUNDLE_DIR:courage>"
            VERBATIM)
    else()
        set(CR_MACOS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/macos/CourageReborn.icns")
        target_sources(courage PRIVATE "${CR_MACOS_ICON}")
        set_source_files_properties("${CR_MACOS_ICON}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        set_target_properties(courage PROPERTIES MACOSX_BUNDLE_ICON_FILE "CourageReborn.icns")
    endif()
else()
    add_executable(courage ${GAME_SOURCES} ${PORT_SOURCES})
    set_target_properties(courage PROPERTIES OUTPUT_NAME "CourageReborn")
endif()

if(WIN32)
    enable_language(RC)
    set(CR_WINDOWS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/windows/CourageReborn.ico")
    set(CR_WINDOWS_RC "${CMAKE_CURRENT_BINARY_DIR}/generated/CourageReborn.rc")
    set(CR_WINDOWS_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/assets/windows/CourageReborn.manifest")
    if(MSVC)
        target_sources(courage PRIVATE "${CR_WINDOWS_MANIFEST}")
        set(CR_WINDOWS_MANIFEST_RESOURCE "")
    else()
        set(CR_WINDOWS_MANIFEST_RESOURCE "1 24 \"${CR_WINDOWS_MANIFEST}\"")
    endif()
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/assets/windows/CourageReborn.rc.in" "${CR_WINDOWS_RC}" @ONLY)
    set_source_files_properties("${CR_WINDOWS_RC}" PROPERTIES OBJECT_DEPENDS "${CR_WINDOWS_ICON};${CR_WINDOWS_MANIFEST}")
    add_library(cr_windows_resources OBJECT "${CR_WINDOWS_RC}")
    target_link_libraries(courage PRIVATE cr_windows_resources)
    set_target_properties(courage PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
endif()

if(COMMAND target_precompile_headers)
    target_precompile_headers(courage PRIVATE
    ${GAME_ROOT}/libs/JSystem/include/JSystem/JSystem.pch
    ${GAME_ROOT}/include/d/dolzel.pch
    ${GAME_ROOT}/include/d/dolzel_rel.pch
    ${GAME_ROOT}/include/d/dolzel_base.pch
    ${GAME_ROOT}/include/m_Do/machine.pch
    )
    target_compile_options(courage PRIVATE
        "$<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:Clang,AppleClang>>:SHELL:-Xclang -fno-pch-timestamp>")
endif()
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/shims/game/os/pch_fix.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# Objective-C/C++ sources can't use the C++ PCH
if(APPLE)
    get_target_property(_cr_all_sources courage SOURCES)
    foreach(_src IN LISTS _cr_all_sources)
        if(_src MATCHES "\\.(m|mm)$")
            set_source_files_properties(${_src} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
        endif()
    endforeach()
endif()

# =============================================================================
# Setup: Architecture & compile definitions
# =============================================================================

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/setup/compile_defs.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/setup/arch.cmake)

# =============================================================================
# Dependencies
# =============================================================================

set(RAINFALL_SHADERCROSS_FROM_SOURCE ON CACHE BOOL "" FORCE)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps/dependencies.cmake)

if(CR_UI_CREACT)
    target_link_libraries(courage PRIVATE creact creact::module_svg_raster ZLIB::ZLIB)
    if(BUILD_SWITCH)
        target_link_libraries(courage PRIVATE creact::nx)
    endif()
    target_compile_definitions(courage PRIVATE CR_UI_CREACT=1)
    target_include_directories(courage PRIVATE ${nlohmann_json_SOURCE_DIR}/include)

    set(_cr_stage_ui_without_link OFF)
    if(TARGET cr_creact_ui_dist)
        add_dependencies(courage cr_creact_ui_dist)
        if(POLICY CMP0112 AND (MSVC OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
            set(_cr_stage_ui_without_link ON)
        else()
            set_property(TARGET courage APPEND PROPERTY LINK_DEPENDS "${CR_UI_STAMP}")
        endif()
    endif()

    if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        set(_cr_ui_target_dir "$<TARGET_BUNDLE_CONTENT_DIR:courage>/Resources/ui")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(_cr_ui_target_dir "$<TARGET_BUNDLE_DIR:courage>/ui")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
        set(_cr_ui_target_dir "${CMAKE_CURRENT_SOURCE_DIR}/android/app/build/generated-assets/ui")
    else()
        set(_cr_ui_target_dir "$<TARGET_FILE_DIR:courage>/ui")
    endif()

    set(_cr_stage_ui_command ${CMAKE_COMMAND}
        -DUI_DIST_DIR=${CR_UI_DIST_DIR}
        -DUI_TARGET_DIR=${_cr_ui_target_dir}
        -DUI_SHADER_DIR=${CREACT_STAGED_SHADER_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/stage_ui.cmake)

    if(_cr_stage_ui_without_link)
        set(_cr_ui_staged_stamp "${CMAKE_CURRENT_BINARY_DIR}/creact_ui_staged.stamp")
        add_custom_command(
            OUTPUT "${_cr_ui_staged_stamp}"
            COMMAND ${_cr_stage_ui_command}
            COMMAND ${CMAKE_COMMAND} -E touch "${_cr_ui_staged_stamp}"
            DEPENDS "${CR_UI_STAMP}" ${CREACT_SHADER_FILES} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/stage_ui.cmake"
            COMMENT "courage: staging the creact UI"
            VERBATIM)
        add_custom_target(cr_stage_ui DEPENDS "${_cr_ui_staged_stamp}")
        add_dependencies(cr_stage_ui cr_creact_ui_dist)
        if(TARGET ${CREACT_SHADER_TARGET})
            add_dependencies(cr_stage_ui ${CREACT_SHADER_TARGET})
        endif()
        add_dependencies(courage cr_stage_ui)
    else()
        add_custom_command(TARGET courage POST_BUILD COMMAND ${_cr_stage_ui_command} VERBATIM)
    endif()
endif()

# =============================================================================
# Include Directories
# =============================================================================

target_include_directories(courage PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${GAME_ROOT}/include"
    "${GAME_ROOT}/src"
    "${GAME_ROOT}/libs/JSystem/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/rainfall/external/stb"
    "${GAME_ROOT}/assets/RZDP01"
)


target_compile_options(courage PRIVATE
    $<$<COMPILE_LANGUAGE:C,CXX>:
        $<$<CXX_COMPILER_ID:MSVC>:/FIglobal.h>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-include>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:global.h>
    >
)

if(MSVC)
    target_compile_options(courage PRIVATE
        /permissive
        /wd4244 /wd4267 /wd4305 /wd4996 /wd5033 /wd4005 /wd4838
        /we4302 /we4311 /we4312
        /bigobj
        $<$<CONFIG:RelWithDebInfo>:/Oy->
        $<$<CONFIG:RelWithDebInfo>:/Zo>)
    target_compile_definitions(courage PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_options(courage PRIVATE
        /INCREMENTAL:NO
        $<$<CONFIG:Debug>:/DEBUG:FULL>
        $<$<CONFIG:Release>:/DEBUG:FULL>
        $<$<CONFIG:RelWithDebInfo>:/DEBUG:FULL>)
endif()

if(WIN32 AND NOT MSVC)
    target_compile_options(courage PRIVATE
        $<$<CONFIG:Release>:-g>
        $<$<CONFIG:Release>:-gcodeview>
        $<$<CONFIG:RelWithDebInfo>:-gcodeview>)
    target_link_options(courage PRIVATE
        $<$<CONFIG:Release>:-Wl,--pdb=$<TARGET_FILE_DIR:courage>/$<TARGET_FILE_BASE_NAME:courage>.pdb>
        $<$<CONFIG:RelWithDebInfo>:-Wl,--pdb=$<TARGET_FILE_DIR:courage>/$<TARGET_FILE_BASE_NAME:courage>.pdb>)
endif()

if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    if(MSVC)
        target_link_options(courage PRIVATE /LARGEADDRESSAWARE)
    else()
        target_link_options(courage PRIVATE -Wl,--large-address-aware)
    endif()
endif()

# =============================================================================
# Helper Libraries & Linking
# =============================================================================

if(WIN32 AND MSVC)
    target_link_libraries(courage PRIVATE rainfall)
    target_link_options(courage PRIVATE "/WHOLEARCHIVE:$<TARGET_FILE_NAME:rainfall>")
elseif(WIN32)
    target_link_libraries(courage PRIVATE
        -Wl,--whole-archive
        rainfall
        -Wl,--no-whole-archive)
elseif(APPLE)
    target_link_libraries(courage PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,rainfall>")
else()
    target_link_libraries(courage PRIVATE rainfall)
endif()

if(CR_DISCORD_RPC)
    target_compile_definitions(courage PRIVATE CR_DISCORD_RPC=1)
endif()

target_link_libraries(courage PRIVATE
    siphon
    rainfall
    $<TARGET_NAME_IF_EXISTS:spdlog::spdlog>
    gcesfa
    $<$<TARGET_EXISTS:sanitizers>:sanitizers>
    fmt::fmt
    Reservoir::Reservoir
)

if(APPLE)
    target_link_libraries(courage PRIVATE
        "-framework CoreFoundation"
        "-framework Metal"
        "-framework Foundation"
        "-weak_framework MetalFX"
    )
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        target_link_libraries(courage PRIVATE
            "-framework UIKit"
            "-framework CoreMotion"
            "-framework UniformTypeIdentifiers"
        )
    endif()
endif()

if(WIN32)
    target_link_libraries(courage PRIVATE dbghelp)
endif()

if(BUILD_SWITCH)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/switch.cmake)
endif()


# =============================================================================
# Versioning
# =============================================================================

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/cr/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/cr_version.hpp
)

# =============================================================================
# Post-Build Assets & Dynamic Libraries Copying
# =============================================================================

foreach(_runtime_dep dxcompiler dxildll)
    if(TARGET ${_runtime_dep})
        add_custom_command(TARGET courage POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:${_runtime_dep}>" "$<TARGET_FILE_DIR:courage>"
            VERBATIM)
    endif()
endforeach()

# The Windows SDK ships a dxcompiler.dll without a SPIR-V backend, which SDL_shadercross
# needs for Vulkan. Prefer an override DLL when one is available.
if(WIN32 AND NOT CR_DXC_RUNTIME_DLL)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_cr_dxc_arch_dir "x64")
    else()
        set(_cr_dxc_arch_dir "x86")
    endif()
    set(_cr_dxc_bundled "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/dxc/${_cr_dxc_arch_dir}/dxcompiler.dll")
    if(EXISTS "${_cr_dxc_bundled}")
        set(CR_DXC_RUNTIME_DLL "${_cr_dxc_bundled}" CACHE FILEPATH
            "dxcompiler.dll deployed next to the executable (must support SPIR-V)")
    elseif(DEFINED ENV{VULKAN_SDK} AND EXISTS "$ENV{VULKAN_SDK}/Bin/dxcompiler.dll")
        set(CR_DXC_RUNTIME_DLL "$ENV{VULKAN_SDK}/Bin/dxcompiler.dll" CACHE FILEPATH
            "dxcompiler.dll deployed next to the executable (must support SPIR-V)")
    else()
        message(WARNING
            "No SPIR-V capable dxcompiler.dll found - the Vulkan backend will fail to "
            "compile shaders at runtime (OpenGL is unaffected; run with --backend opengl).\n"
            "Fix by any one of:\n"
            "  - install the Vulkan SDK (provides Bin/dxcompiler.dll)\n"
            "  - drop a SPIR-V capable dxcompiler.dll in "
            "pc/thirdparty/dxc/${_cr_dxc_arch_dir}/ (from the DirectXShaderCompiler releases)\n"
            "  - configure with -DCR_DXC_RUNTIME_DLL=<path to dxcompiler.dll>")
    endif()
endif()

if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
    add_custom_command(TARGET courage POST_BUILD
        COMMAND "$<$<BOOL:$<TARGET_RUNTIME_DLLS:courage>>:${CMAKE_COMMAND};-E;copy_if_different;$<TARGET_RUNTIME_DLLS:courage>;$<TARGET_FILE_DIR:courage>>"
        COMMAND_EXPAND_LISTS)
endif()

if(NOT APPLE AND TARGET DirectXShaderCompiler::dxcompiler)
    foreach(_dxc_imported DirectXShaderCompiler::dxcompiler DirectXShaderCompiler::dxil)
        if(TARGET ${_dxc_imported})
            get_target_property(_dxc_imported_loc ${_dxc_imported} IMPORTED_LOCATION)
            if(_dxc_imported_loc AND _dxc_imported_loc MATCHES "\.(dll|so|dylib)$")
                add_custom_command(TARGET courage POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_dxc_imported_loc}" "$<TARGET_FILE_DIR:courage>"
                    VERBATIM)
            endif()
        endif()
    endforeach()
endif()

# Runs last so it wins over any dxcompiler.dll copied by the rules above.
if(WIN32 AND CR_DXC_RUNTIME_DLL)
    add_custom_command(TARGET courage POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CR_DXC_RUNTIME_DLL}" "$<TARGET_FILE_DIR:courage>"
        VERBATIM)
endif()

if(APPLE AND TARGET DirectXShaderCompiler::dxcompiler)
    get_target_property(_dxc_loc DirectXShaderCompiler::dxcompiler IMPORTED_LOCATION)
    if(_dxc_loc)
        get_filename_component(_dxc_dir "${_dxc_loc}" DIRECTORY)
        set_property(TARGET courage APPEND PROPERTY BUILD_RPATH "${_dxc_dir}")
        add_custom_command(TARGET courage POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${_dxc_loc}" "$<TARGET_FILE_DIR:courage>"
            VERBATIM)
    endif()
endif()

if(USE_TRACY)
    target_link_libraries(courage PRIVATE Tracy::TracyClient)
    target_compile_definitions(courage PRIVATE USE_TRACY=1)
endif()
