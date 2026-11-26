if(NOT EXISTS "${UI_DIST_DIR}/app.bundle.js")
    message(WARNING
        "courage: no app.bundle.js in ${UI_DIST_DIR}. "
        "The creact overlay will be empty until the React app is built "
        "(cd pc/ui && bun install && bun run build).")
    return()
endif()

if(NOT EXISTS "${UI_DIST_DIR}/theme.json")
    message(WARNING
        "courage: no theme.json in ${UI_DIST_DIR}. The default ui theme will not be "
        "detected until pc/ui/public/theme.json is restored and the UI is rebuilt.")
endif()

set(_theme_dir "${UI_TARGET_DIR}/default")

if(EXISTS "${UI_TARGET_DIR}/app.bundle.js")
    file(GLOB _flat_entries "${UI_TARGET_DIR}/*")
    foreach(_entry IN LISTS _flat_entries)
        get_filename_component(_name "${_entry}" NAME)
        if(NOT _name STREQUAL "shaders" AND NOT _name STREQUAL "default")
            file(REMOVE_RECURSE "${_entry}")
        endif()
    endforeach()
endif()

file(MAKE_DIRECTORY "${_theme_dir}")
file(GLOB_RECURSE _staged_files RELATIVE "${_theme_dir}" "${_theme_dir}/*")
foreach(_rel IN LISTS _staged_files)
    if(NOT EXISTS "${UI_DIST_DIR}/${_rel}")
        file(REMOVE "${_theme_dir}/${_rel}")
    endif()
endforeach()
file(GLOB _entries "${UI_DIST_DIR}/*")
foreach(_entry IN LISTS _entries)
    file(COPY "${_entry}" DESTINATION "${_theme_dir}")
endforeach()

if(UI_SHADER_DIR AND EXISTS "${UI_SHADER_DIR}")
    file(GLOB _shaders "${UI_SHADER_DIR}/*")
    set(_staged 0)
    foreach(_shader IN LISTS _shaders)
        file(SIZE "${_shader}" _size)
        if(_size GREATER 0)
            file(MAKE_DIRECTORY "${UI_TARGET_DIR}/shaders")
            file(COPY "${_shader}" DESTINATION "${UI_TARGET_DIR}/shaders")
            math(EXPR _staged "${_staged} + 1")
        endif()
    endforeach()
    if(_staged EQUAL 0)
        message(WARNING
            "courage: no usable shader blobs in ${UI_SHADER_DIR}. The creact SDL3 GPU "
            "backend will build no pipelines and the overlay will stay blank.")
    endif()
endif()
