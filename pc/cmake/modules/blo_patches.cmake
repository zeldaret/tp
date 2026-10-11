set(CR_BLO_PATCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/custom_blos")
set(CR_BLO_PATCH_SOURCE "${CMAKE_BINARY_DIR}/generated/embedded_blo_patches.cpp")

file(GLOB CR_BLO_PATCH_FILES CONFIGURE_DEPENDS "${CR_BLO_PATCH_DIR}/*.json")
list(SORT CR_BLO_PATCH_FILES)

set(CR_BLO_PATCH_ENTRIES "")
foreach(patch_file IN LISTS CR_BLO_PATCH_FILES)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch_file}")
    file(READ "${patch_file}" patch_text)
    if(patch_text MATCHES "\\)crjson\"")
        message(FATAL_ERROR "${patch_file} contains the raw string terminator )crjson\"")
    endif()
    string(APPEND CR_BLO_PATCH_ENTRIES "    R\"crjson(${patch_text})crjson\",\n")
endforeach()

if(CR_BLO_PATCH_ENTRIES)
    set(CR_BLO_PATCH_ARRAY "static const std::string_view kPatches[] = {\n${CR_BLO_PATCH_ENTRIES}};\n\nstd::span<const std::string_view> embeddedBloPatches() {\n    return kPatches;\n}")
else()
    set(CR_BLO_PATCH_ARRAY "std::span<const std::string_view> embeddedBloPatches() {\n    return {};\n}")
endif()

file(GENERATE OUTPUT "${CR_BLO_PATCH_SOURCE}" CONTENT
"#include \"cr/patching/embedded_blo_patches.hpp\"

namespace cr::patching {

${CR_BLO_PATCH_ARRAY}

}  // namespace cr::patching
")

list(APPEND PORT_SOURCES "${CR_BLO_PATCH_SOURCE}")
