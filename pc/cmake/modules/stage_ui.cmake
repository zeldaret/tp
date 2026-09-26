if(NOT EXISTS "${UI_DIST_DIR}/app.bundle.js")
    message(WARNING
        "courage: no app.bundle.js in ${UI_DIST_DIR}. "
        "The creact overlay will be empty until the React app is built "
        "(cd pc/ui && bun install && bun run build).")
    return()
endif()

file(MAKE_DIRECTORY "${UI_TARGET_DIR}")
file(GLOB_RECURSE _staged_files RELATIVE "${UI_TARGET_DIR}" "${UI_TARGET_DIR}/*")
foreach(_rel IN LISTS _staged_files)
    if(NOT _rel MATCHES "^shaders/" AND NOT EXISTS "${UI_DIST_DIR}/${_rel}")
        file(REMOVE "${UI_TARGET_DIR}/${_rel}")
    endif()
endforeach()
file(GLOB _entries "${UI_DIST_DIR}/*")
foreach(_entry IN LISTS _entries)
    file(COPY "${_entry}" DESTINATION "${UI_TARGET_DIR}")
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
