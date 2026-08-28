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

# JSystem
file(GLOB_RECURSE _jsystem_sources "${GAME_ROOT}/libs/JSystem/src/*.cpp" "${GAME_ROOT}/libs/JSystem/src/*.c")
list(APPEND GAME_SOURCES ${_jsystem_sources})

# use pc/src/d/actor/d_a_movie_player_pc.cpp instead
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_a_movie_player\\.cpp$")

# d_home_button.cpp: Wii only logic
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_home_button\\.cpp$")

# d_cursor_mng.cpp: Wii only logic
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_cursor_mng\\.cpp$")

# d_error_msg.cpp: Wii only logic
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_error_msg\\.cpp$")

# m_Do_printf.cpp: use rainfall stuff
list(FILTER GAME_SOURCES EXCLUDE REGEX "m_Do_printf\\.cpp$")

# Z2DebugSys.cpp: audio debug menu tooling
list(FILTER GAME_SOURCES EXCLUDE REGEX "Z2DebugSys\\.cpp$")

# Z2WaveArcLoader.cpp: JAW debug window
list(FILTER GAME_SOURCES EXCLUDE REGEX "Z2WaveArcLoader\\.cpp$")

# JHIRMcc.cpp / JHIMccBuf.cpp: HIO2 devkit USB debugger
list(FILTER GAME_SOURCES EXCLUDE REGEX "JHIRMcc\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "JHIMccBuf\\.cpp$")

# osdsp.cpp / osdsp_task.cpp: GameCube DSP hardware register
list(FILTER GAME_SOURCES EXCLUDE REGEX "osdsp\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "osdsp_task\\.cpp$")

# c_dylink.cpp: GameCube/Wii REL dynamic module loading
list(FILTER GAME_SOURCES EXCLUDE REGEX "c_dylink\\.cpp$")

# d_debug_viewer.cpp / d_event_debug.cpp / d_kankyo_debug.cpp: debug
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_debug_viewer\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_event_debug\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_kankyo_debug\\.cpp$")

# d_jcam_editor.cpp / d_jpreviewer.cpp: JStudio camera/scene editor 
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_jcam_editor\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "d_jpreviewer\\.cpp$")

# m_Do_hostIO.cpp: mDoHIO_root_c HIO tree root
list(FILTER GAME_SOURCES EXCLUDE REGEX "m_Do_hostIO\\.cpp$")

# JStudioPreviewer / JStudioCameraEditor / JStudioToolLibrary: editor tooling
list(FILTER GAME_SOURCES EXCLUDE REGEX "JStudio/JStudioPreviewer/")
list(FILTER GAME_SOURCES EXCLUDE REGEX "JStudio/JStudioCameraEditor/")
list(FILTER GAME_SOURCES EXCLUDE REGEX "JStudio/JStudioToolLibrary/")

# JGadget std-stream.cpp / std-streambuf.cpp: incomplete TStream base
list(FILTER GAME_SOURCES EXCLUDE REGEX "JGadget/std-stream\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "JGadget/std-streambuf\\.cpp$")

# JOREntry.cpp / JHIhioASync.cpp: HIO2 devkit USB debugger
list(FILTER GAME_SOURCES EXCLUDE REGEX "JHostIO/JOREntry\\.cpp$")
list(FILTER GAME_SOURCES EXCLUDE REGEX "JHostIO/JHIhioASync\\.cpp$")

# Z2SoundPlayer.cpp: audio debug menu tooling
list(FILTER GAME_SOURCES EXCLUDE REGEX "Z2SoundPlayer\\.cpp$")

# Z2F1TestWindow.cpp: audio debug test window
list(FILTER GAME_SOURCES EXCLUDE REGEX "Z2F1TestWindow\\.cpp$")
