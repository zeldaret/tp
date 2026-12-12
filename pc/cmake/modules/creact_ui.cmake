option(CR_BUILD_CREACT_UI "Build the creact React UI in pc/ui/ during the C++ build" ON)

set(CR_UI_SRC_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(CR_UI_DIST_DIR "${CR_UI_SRC_DIR}/dist" CACHE INTERNAL "Built creact UI bundle")

if(NOT CR_BUILD_CREACT_UI)
    return()
endif()

if(CR_BUN)
    set(_bun "${CR_BUN}")
elseif(DEFINED ENV{BUN})
    set(_bun "$ENV{BUN}")
else()
    find_program(_bun bun)
    if(NOT _bun AND WIN32 AND DEFINED ENV{USERPROFILE}
       AND EXISTS "$ENV{USERPROFILE}/.bun/bin/bun.exe")
        set(_bun "$ENV{USERPROFILE}/.bun/bin/bun.exe")
    elseif(NOT _bun AND DEFINED ENV{HOME} AND EXISTS "$ENV{HOME}/.bun/bin/bun")
        set(_bun "$ENV{HOME}/.bun/bin/bun")
    endif()
endif()

if(NOT _bun)
    message(WARNING
        "creact: bun not found, so the React UI will not be built. Install bun, set -DCR_BUN=<path>, "
        "export BUN, or configure with -DCR_BUILD_CREACT_UI=OFF and build pc/ui yourself.")
    return()
endif()

message(STATUS "creact: bun = ${_bun}")

set(CR_UI_DIST_DIR "${CMAKE_CURRENT_BINARY_DIR}/ui_dist" CACHE INTERNAL "Built creact UI bundle")

file(GLOB_RECURSE _ui_sources CONFIGURE_DEPENDS
    "${CR_UI_SRC_DIR}/src/*.ts"
    "${CR_UI_SRC_DIR}/src/*.tsx"
    "${CR_UI_SRC_DIR}/src/*.css"
    "${CR_UI_SRC_DIR}/public/*"
    "${CR_UI_SRC_DIR}/package.json"
    "${CR_UI_SRC_DIR}/bun.lock"
    "${CR_UI_SRC_DIR}/tsconfig.json"
    "${CR_UI_SRC_DIR}/vite.config.ts"
    "${_creact_root}/compiler/runtime-js/src/*"
    "${_creact_root}/compiler/vite-plugin-creact/src/*"
)

set(_ui_stamp "${CMAKE_CURRENT_BINARY_DIR}/creact_ui.stamp")
if(NOT EXISTS "${CR_UI_DIST_DIR}/app.bundle.js")
    file(REMOVE "${_ui_stamp}")
endif()

add_custom_command(
    OUTPUT  "${_ui_stamp}"
    COMMAND ${CMAKE_COMMAND}
        -DBUN=${_bun}
        -DUI_DIR=${CR_UI_SRC_DIR}
        -DCREACT_ROOT=${_creact_root}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/install_creact_ui_deps.cmake"
    COMMAND "${_bun}" run build --outDir "${CR_UI_DIST_DIR}" --emptyOutDir
    COMMAND ${CMAKE_COMMAND} -E touch "${_ui_stamp}"
    WORKING_DIRECTORY "${CR_UI_SRC_DIR}"
    DEPENDS ${_ui_sources}
    COMMENT "creact: building the React UI in ${CR_UI_SRC_DIR}"
    VERBATIM
)

add_custom_target(cr_creact_ui_dist ALL DEPENDS "${_ui_stamp}")
set(CR_UI_STAMP "${_ui_stamp}")
