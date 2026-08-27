# =============================================================================
# Original Game Source Files
# =============================================================================

set(GAME_SRC_DIRS
    c
    d
    f_ap
    f_op
    f_pc
    m_Do
    SSystem
    Z2AudioLib
)

set(GAME_SOURCES ${GAME_ROOT}/src/m_Do/m_Do_main.cpp)
foreach(dir ${GAME_SRC_DIRS})
    file(GLOB_RECURSE _dir_sources "${GAME_ROOT}/src/${dir}/*.cpp" "${GAME_ROOT}/src/${dir}/*.c")
    list(APPEND GAME_SOURCES ${_dir_sources})
endforeach()
