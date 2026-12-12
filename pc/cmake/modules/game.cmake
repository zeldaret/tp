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
    file(GLOB_RECURSE _dir_sources CONFIGURE_DEPENDS "${GAME_ROOT}/src/${dir}/*.cpp" "${GAME_ROOT}/src/${dir}/*.c")
    list(APPEND GAME_SOURCES ${_dir_sources})
endforeach()

# JSystem
file(GLOB_RECURSE _jsystem_sources CONFIGURE_DEPENDS "${GAME_ROOT}/libs/JSystem/src/*.cpp" "${GAME_ROOT}/libs/JSystem/src/*.c")
list(APPEND GAME_SOURCES ${_jsystem_sources})

# Excludes a source file from GAME_SOURCES by exact filename (basename match)
# Usage: exclude_game_source(<filename> "<reason>")
function(exclude_game_source filename reason)
    set(_matched FALSE)
    foreach(src ${GAME_SOURCES})
        get_filename_component(_basename ${src} NAME)
        if(_basename STREQUAL filename)
            list(REMOVE_ITEM GAME_SOURCES ${src})
            set(_matched TRUE)
        endif()
    endforeach()
    if(NOT _matched)
        message(WARNING "exclude_game_source: '${filename}' not found in GAME_SOURCES (reason: ${reason})")
    endif()
    set(GAME_SOURCES ${GAME_SOURCES} PARENT_SCOPE)
endfunction()

# Excludes all source files under a directory path fragment
# Usage: exclude_game_source_dir(<path_fragment> "<reason>")
function(exclude_game_source_dir path_fragment reason)
    set(_kept "")
    set(_matched FALSE)
    foreach(src ${GAME_SOURCES})
        if(src MATCHES "${path_fragment}")
            set(_matched TRUE)
        else()
            list(APPEND _kept ${src})
        endif()
    endforeach()
    if(NOT _matched)
        message(WARNING "exclude_game_source_dir: '${path_fragment}' matched nothing (reason: ${reason})")
    endif()
    set(GAME_SOURCES ${_kept} PARENT_SCOPE)
endfunction()

# pc reimplementations
exclude_game_source(d_a_movie_player.cpp "PC replacement used instead")
exclude_game_source(m_Do_dvd_thread.cpp  "PC replacement used instead")

# Wii only logic
exclude_game_source(d_home_button.cpp "Wii only logic")
exclude_game_source(d_cursor_mng.cpp  "Wii only logic")
exclude_game_source(d_error_msg.cpp   "Wii only logic")

# use rainfall stuff
exclude_game_source(m_Do_printf.cpp "use rainfall stuff")

# JAW debug window
exclude_game_source(Z2WaveArcLoader.cpp "JAW debug window")

# HIO2 devkit USB debugger
exclude_game_source(JHIRMcc.cpp   "HIO2 devkit USB debugger")
exclude_game_source(JHIMccBuf.cpp "HIO2 devkit USB debugger")

# GameCube DSP hardware register
exclude_game_source(osdsp.cpp      "GameCube DSP hardware register")
exclude_game_source(osdsp_task.cpp "GameCube DSP hardware register")
exclude_game_source(dspproc.cpp    "GameCube DSP hardware register")
exclude_game_source(dsptask.cpp    "GameCube DSP hardware register")

# GameCube/Wii REL dynamic module loading
exclude_game_source(c_dylink.cpp "GameCube/Wii REL dynamic module loading")

# debug
exclude_game_source(d_debug_viewer.cpp "debug")
exclude_game_source(d_event_debug.cpp  "debug")
exclude_game_source(d_kankyo_debug.cpp "debug")

# JStudio camera/scene editor
exclude_game_source(d_jcam_editor.cpp "JStudio camera/scene editor")
exclude_game_source(d_jpreviewer.cpp  "JStudio camera/scene editor")

if(NOT GAME_DEBUG)
    # mDoHIO_root_c HIO tree root
    exclude_game_source(m_Do_hostIO.cpp "mDoHIO_root_c HIO tree root")

    # audio debug menu tooling
    exclude_game_source(Z2DebugSys.cpp "audio debug menu tooling")
    exclude_game_source(Z2SoundPlayer.cpp "audio debug menu tooling")

    # audio debug test window
    exclude_game_source(Z2F1TestWindow.cpp "audio debug test window")
endif()

# editor tooling
exclude_game_source_dir("JStudio/JStudioPreviewer/"    "editor tooling")
exclude_game_source_dir("JStudio/JStudioCameraEditor/" "editor tooling")
exclude_game_source_dir("JStudio/JStudioToolLibrary/"  "editor tooling")

# incomplete TStream base
exclude_game_source(std-stream.cpp    "incomplete TStream base")
exclude_game_source(std-streambuf.cpp "incomplete TStream base")

# HIO2 devkit USB debugger
exclude_game_source(JOREntry.cpp    "HIO2 devkit USB debugger")
exclude_game_source(JHIhioASync.cpp "HIO2 devkit USB debugger")

# actor
exclude_game_source(d_a_npc2.cpp "included by d_a_npc.cpp")
exclude_game_source(d_a_npc4.cpp "included by d_a_npc.cpp")
