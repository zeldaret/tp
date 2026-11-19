set_target_properties(courage PROPERTIES SUFFIX ".elf")

target_compile_options(courage BEFORE PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-include${CMAKE_CURRENT_SOURCE_DIR}/include/cr/platform/impl/switch_predefs.hpp>
)

target_link_libraries(courage PRIVATE nx m)

find_program(NX_ELF2NRO_EXE elf2nro HINTS "${DEVKITPRO}/tools/bin")
find_program(NX_NACPTOOL_EXE nacptool HINTS "${DEVKITPRO}/tools/bin")
if(NOT NX_ELF2NRO_EXE OR NOT NX_NACPTOOL_EXE)
    message(FATAL_ERROR "elf2nro and nacptool were not found in ${DEVKITPRO}/tools/bin (devkitPro switch-tools).")
endif()

set(SWITCH_NRO_AUTHOR "Linifadomra" CACHE STRING "Author shown in the homebrew menu")
set(SWITCH_NACP "${CMAKE_CURRENT_BINARY_DIR}/CourageReborn.nacp")
set(SWITCH_NRO "${CMAKE_CURRENT_BINARY_DIR}/CourageReborn.nro")

set(SWITCH_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/switch/icon.jpg")
if(NOT EXISTS "${SWITCH_ICON}")
    set(SWITCH_ICON "${DEVKITPRO}/libnx/default_icon.jpg")
endif()

add_custom_command(
    OUTPUT "${SWITCH_NACP}"
    COMMAND "${NX_NACPTOOL_EXE}" --create "${APP_NAME}" "${SWITCH_NRO_AUTHOR}" "${APP_VERSION}" "${SWITCH_NACP}"
    COMMENT "Generating CourageReborn.nacp"
    VERBATIM
)

add_custom_command(
    OUTPUT "${SWITCH_NRO}"
    COMMAND "${NX_ELF2NRO_EXE}" "$<TARGET_FILE:courage>" "${SWITCH_NRO}"
        "--icon=${SWITCH_ICON}" "--nacp=${SWITCH_NACP}"
    DEPENDS courage "${SWITCH_NACP}" "${SWITCH_ICON}"
    COMMENT "Packaging CourageReborn.nro"
    VERBATIM
)

add_custom_target(courage_nro ALL DEPENDS "${SWITCH_NRO}")
