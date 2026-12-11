if(NOT PC_MOD)
    target_compile_definitions(courage PRIVATE PC_MOD=0)
else()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    set(PETRICHOR_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/petrichor" EXCLUDE_FROM_ALL)

    foreach(_cr_luau_property COMPILE_DEFINITIONS INTERFACE_COMPILE_DEFINITIONS)
        get_target_property(_cr_luau_definitions Luau.VM ${_cr_luau_property})
        if(_cr_luau_definitions)
            list(FILTER _cr_luau_definitions EXCLUDE REGEX "^LUA_USE_LONGJMP=")
            set_property(TARGET Luau.VM PROPERTY ${_cr_luau_property} "${_cr_luau_definitions}")
        endif()
    endforeach()
    target_compile_definitions(Luau.VM PUBLIC LUA_USE_LONGJMP=0)
    target_compile_definitions(sol_luau INTERFACE SOL_EXCEPTIONS_SAFE_PROPAGATION=1)
    if(MSVC)
        target_compile_options(Luau.VM PRIVATE /EHc-)
        target_compile_options(petrichor PRIVATE /EHc-)
        set(_cr_mod_eh_sources ${PORT_SOURCES})
        list(FILTER _cr_mod_eh_sources INCLUDE REGEX "/src/mod/")
        set_property(SOURCE ${_cr_mod_eh_sources} APPEND PROPERTY COMPILE_OPTIONS /EHc-)
    endif()

    set(AUGMENT_TESTS OFF CACHE BOOL "" FORCE)
    set(AUGMENT_INSTALL OFF CACHE BOOL "" FORCE)
    set(AUGMENT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(AUGMENT_USE_FETCHCONTENT OFF CACHE BOOL "" FORCE)

    set(AUGMENT_PREFIX_EXCLUSIONS
        "cr::"
        "crlog::"
        "rainfall::"
        "Rainfall::"
        "rf"
        "siphon::"
        "gcesfa::"
        "creact::"
        "petrichor::"
        "sol::"
        "Luau::"
        "CLI::"
        "spdlog::"
        "fmt::"
        "ImGui"
        "SDL_"
        "stbi_"
        "lua_"
        "luaL_"
        "luau_"
    )
    set(AUGMENT_SUBSTR_EXCLUSIONS
        "Petrichor"
        "petrichor"
    )

    if(WIN32 AND (NOT TARGET minhook::minhook AND NOT TARGET minhook))
        include(FetchContent)
        FetchContent_Declare(
        minhook
        GIT_REPOSITORY https://github.com/tsudakageyu/minhook.git
        GIT_TAG        8af6b4acae5a9388fd742b56fa79ece89d96f823
        )

        FetchContent_MakeAvailable(minhook)
        add_library(minhook::minhook ALIAS minhook)
    endif()

    set(OPUS_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
    set(OPUS_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(OPUS_INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "" FORCE)
    set(OPUS_INSTALL_CMAKE_CONFIG_MODULE OFF CACHE BOOL "" FORCE)

    include(FetchContent)
    FetchContent_Declare(
    opus
    GIT_REPOSITORY https://github.com/xiph/opus.git
    GIT_TAG        0145a6248c2171bb6c4e03fb54fe016b5123e37e
    )

    FetchContent_MakeAvailable(opus)
    if (ANDROID AND TARGET opus)
        set_target_properties(opus PROPERTIES
            POSITION_INDEPENDENT_CODE ON
            C_VISIBILITY_PRESET hidden)
    endif()

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/augment" EXCLUDE_FROM_ALL)
    unset(AUGMENT_PREFIX_EXCLUSIONS)
    unset(AUGMENT_SUBSTR_EXCLUSIONS)

    target_compile_definitions(augment PUBLIC AUGMENT_STATIC_DEFINE)

    if(WIN32)
        target_link_libraries(courage PRIVATE petrichor augment minhook::minhook opus)
    elseif(APPLE)
        target_link_libraries(courage PRIVATE petrichor augment dobby opus "-framework Security")
    else()
        target_link_libraries(courage PRIVATE petrichor augment dobby opus)
    endif()
    get_target_property(_cr_petrichor_source petrichor SOURCE_DIR)
    target_include_directories(courage PRIVATE "${_cr_petrichor_source}/src" "${CMAKE_BINARY_DIR}/_deps/stb-src" "${_cr_augment_source}/vendor/dobby/include")
    target_compile_definitions(courage PRIVATE PC_MOD=1)
    if(FFI_DLL)
        augment_copy_ffi_dll(courage)
    endif()

    set(_cr_bin2h "${_cr_petrichor_source}/tools/bin2h.py")
    set(_cr_luau_out "${CMAKE_BINARY_DIR}/generated/mod_luau")
    file(MAKE_DIRECTORY "${_cr_luau_out}")
    file(GLOB _cr_luau_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/mod/luau/*.luau")
    set(_cr_luau_headers "")
    foreach(_cr_luau_source IN LISTS _cr_luau_sources)
        get_filename_component(_cr_luau_name "${_cr_luau_source}" NAME_WE)
        set(_cr_luau_header "${_cr_luau_out}/prelude_${_cr_luau_name}_inc.h")
        add_custom_command(
            OUTPUT "${_cr_luau_header}"
            COMMAND "${Python3_EXECUTABLE}" "${_cr_bin2h}" "${_cr_luau_source}" "${_cr_luau_out}" luau
            DEPENDS "${_cr_luau_source}" "${_cr_bin2h}"
            COMMENT "Embedding ${_cr_luau_name}.luau"
            VERBATIM)
        list(APPEND _cr_luau_headers "${_cr_luau_header}")
    endforeach()
    add_custom_target(courage_mod_luau DEPENDS ${_cr_luau_headers})
    add_dependencies(courage courage_mod_luau)
    target_include_directories(courage PRIVATE "${_cr_luau_out}")

    set(_cr_proc_source "${GAME_ROOT}/include/f_pc/f_pc_name.h")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_cr_proc_source}")
    file(READ "${_cr_proc_source}" _cr_proc_text)
    string(FIND "${_cr_proc_text}" "enum {" _cr_proc_begin)
    string(FIND "${_cr_proc_text}" "fpcNm_MAX_NUM" _cr_proc_end)
    if(_cr_proc_begin LESS 0 OR _cr_proc_end LESS _cr_proc_begin)
        message(FATAL_ERROR "could not find the process name enum in ${_cr_proc_source}")
    endif()
    math(EXPR _cr_proc_length "${_cr_proc_end} - ${_cr_proc_begin}")
    string(SUBSTRING "${_cr_proc_text}" ${_cr_proc_begin} ${_cr_proc_length} _cr_proc_enum)
    string(REGEX REPLACE "/[*]([^*]|[*]+[^*/])*[*]+/" "" _cr_proc_enum "${_cr_proc_enum}")
    string(REGEX REPLACE "//[^\n]*" "" _cr_proc_enum "${_cr_proc_enum}")
    string(REGEX MATCHALL "#[^\n]*|fpcNm_[A-Za-z0-9_]+_e" _cr_proc_tokens "${_cr_proc_enum}")
    set(_cr_proc_table "")
    foreach(_cr_proc_token IN LISTS _cr_proc_tokens)
        if(_cr_proc_token MATCHES "^#")
            string(APPEND _cr_proc_table "${_cr_proc_token}\n")
        else()
            string(REGEX REPLACE "^fpcNm_(.*)_e$" "\\1" _cr_proc_name "${_cr_proc_token}")
            string(APPEND _cr_proc_table "{\"${_cr_proc_name}\", ${_cr_proc_token}},\n")
        endif()
    endforeach()
    file(CONFIGURE OUTPUT "${_cr_luau_out}/cr_proc_names_inc.h" CONTENT "${_cr_proc_table}" @ONLY)

    if(CR_AUGMENT_MANIFEST)
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" -c "import clang.cindex; clang.cindex.Index.create()"
            RESULT_VARIABLE _cr_libclang_result
            OUTPUT_QUIET ERROR_QUIET)
        if(NOT _cr_libclang_result EQUAL 0)
            message(FATAL_ERROR
                "CR_AUGMENT_MANIFEST is ON but ${Python3_EXECUTABLE} cannot load the libclang bindings. "
                "Install them with: ${Python3_EXECUTABLE} -m pip install libclang, "
                "or configure with -DCR_AUGMENT_MANIFEST=OFF.")
        endif()

        if(WIN32)
            find_program(CR_LLVM_PDBUTIL llvm-pdbutil)
            if(NOT CR_LLVM_PDBUTIL)
                file(GLOB _cr_vs_pdbutil
                    "C:/Program Files/Microsoft Visual Studio/*/*/VC/Tools/Llvm/x64/bin/llvm-pdbutil.exe"
                    "C:/Program Files (x86)/Microsoft Visual Studio/*/*/VC/Tools/Llvm/x64/bin/llvm-pdbutil.exe")
                if(NOT _cr_vs_pdbutil)
                    message(FATAL_ERROR
                        "CR_AUGMENT_MANIFEST is ON but llvm-pdbutil was not found. "
                        "Add an LLVM bin directory to PATH, install the Visual Studio clang tools, "
                        "or configure with -DCR_AUGMENT_MANIFEST=OFF.")
                endif()
            endif()
        endif()

        get_filename_component(_cr_manifest_root "${GAME_ROOT}" ABSOLUTE)
        set(_cr_manifest_skip_paths "/external/" "${CMAKE_BINARY_DIR}/")
        if(CPM_SOURCE_CACHE)
            list(APPEND _cr_manifest_skip_paths "${CPM_SOURCE_CACHE}/")
        endif()

        set(CR_AUGMENT_JOBS "4" CACHE STRING "Parallel libclang workers for the augment AST walk")
        set(ENV{AUGMENT_JOBS} "${CR_AUGMENT_JOBS}")

        augment_manifest(
            TARGET courage
            OUTPUT "${CMAKE_BINARY_DIR}/augment.bin"
            COMPILE_COMMANDS "${CMAKE_BINARY_DIR}/compile_commands.json"
            PROJECT_ROOT "${_cr_manifest_root}"
            AST_MANIFEST_HINT_DIR "${CMAKE_SOURCE_DIR}/generated"
            SEPARATE_TARGET
            POST_BUILD
            EXCLUDE_PATH ${_cr_manifest_skip_paths}
        )
        add_dependencies(courage courage_augment_phase1)

        add_custom_command(TARGET courage POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_BINARY_DIR}/augment.bin"
                "$<TARGET_FILE_DIR:courage>/augment.bin"
            COMMENT "Copying augment.bin next to the executable"
            VERBATIM
        )
        if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
            add_custom_command(TARGET courage POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_BINARY_DIR}/augment.bin"
                    "$<TARGET_BUNDLE_CONTENT_DIR:courage>/Resources/augment.bin"
                COMMENT "Copying augment.bin to bundle Resources dir"
                VERBATIM
            )
        endif()
    endif()
endif()
