cmake_minimum_required(VERSION 3.20)
project(uam-nx C CXX)

find_package(Git REQUIRED)

CPMAddPackage(
    NAME uam
    GITHUB_REPOSITORY devkitPro/uam
    GIT_TAG 5a5afc2bae8b55409ab36ba45be63fcb73f68993
    DOWNLOAD_ONLY YES
    PATCH_COMMAND ${GIT_EXECUTABLE} apply "${CMAKE_CURRENT_LIST_DIR}/../patches/uam_nx.patch"
)

set(UAM_ROOT "${uam_SOURCE_DIR}")

set(UAM_MESA_DIR "${UAM_ROOT}/mesa-imported")
set(UAM_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(UAM_GEN_GLSL_DIR "${UAM_GEN_DIR}/glsl")
set(UAM_GEN_GLCPP_DIR "${UAM_GEN_DIR}/glsl/glcpp")
file(MAKE_DIRECTORY "${UAM_GEN_GLCPP_DIR}")

find_program(BISON_EXE bison)
find_program(FLEX_EXE flex)
find_program(PYTHON3_EXE python3)
if(NOT BISON_EXE OR NOT FLEX_EXE OR NOT PYTHON3_EXE)
    message(FATAL_ERROR "bison, flex and python3 (with mako) are required to build uam-nx.")
endif()

execute_process(
    COMMAND ${BISON_EXE} -o "${UAM_GEN_GLSL_DIR}/glsl_parser.cpp" -p _mesa_glsl_
        "--defines=${UAM_GEN_GLSL_DIR}/glsl_parser.h" "${UAM_MESA_DIR}/glsl/glsl_parser.yy"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(
    COMMAND ${FLEX_EXE} -o "${UAM_GEN_GLSL_DIR}/glsl_lexer.cpp" "${UAM_MESA_DIR}/glsl/glsl_lexer.ll"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(
    COMMAND ${BISON_EXE} -o "${UAM_GEN_GLCPP_DIR}/glcpp-parse.c" -p glcpp_parser_
        "--defines=${UAM_GEN_GLCPP_DIR}/glcpp-parse.h" "${UAM_MESA_DIR}/glsl/glcpp/glcpp-parse.y"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(
    COMMAND ${FLEX_EXE} -o "${UAM_GEN_GLCPP_DIR}/glcpp-lex.c" "${UAM_MESA_DIR}/glsl/glcpp/glcpp-lex.l"
    COMMAND_ERROR_IS_FATAL ANY)

foreach(_mode enum constant strings)
    if(_mode STREQUAL "enum")
        set(_header "ir_expression_operation.h")
    else()
        set(_header "ir_expression_operation_${_mode}.h")
    endif()
    execute_process(
        COMMAND ${PYTHON3_EXE} "${UAM_MESA_DIR}/glsl/ir_expression_operation.py" ${_mode}
        OUTPUT_FILE "${UAM_GEN_GLSL_DIR}/${_header}"
        COMMAND_ERROR_IS_FATAL ANY)
endforeach()

file(GLOB_RECURSE UAM_SOURCES
    "${UAM_ROOT}/source/*.c"
    "${UAM_ROOT}/source/*.cpp"
    "${UAM_MESA_DIR}/*.c"
    "${UAM_MESA_DIR}/*.cpp"
)
list(FILTER UAM_SOURCES EXCLUDE REGEX "/source/main\.cpp$")

add_library(uam-nx STATIC
    ${UAM_SOURCES}
    "${UAM_GEN_GLSL_DIR}/glsl_parser.cpp"
    "${UAM_GEN_GLSL_DIR}/glsl_lexer.cpp"
    "${UAM_GEN_GLCPP_DIR}/glcpp-parse.c"
    "${UAM_GEN_GLCPP_DIR}/glcpp-lex.c"
)

set_target_properties(uam-nx PROPERTIES
    C_STANDARD 99
    CXX_STANDARD 11
    C_EXTENSIONS ON
    CXX_EXTENSIONS ON
)

target_include_directories(uam-nx SYSTEM PUBLIC
    "${UAM_ROOT}/source"
    "${UAM_MESA_DIR}"
    "${UAM_GEN_DIR}"
    "${UAM_GEN_GLSL_DIR}"
)
target_include_directories(uam-nx PRIVATE
    "${UAM_GEN_GLCPP_DIR}"
)

target_compile_definitions(uam-nx PRIVATE
    _GNU_SOURCE
    _USE_MATH_DEFINES
    HAVE_POSIX_MEMALIGN
    __STDC_FORMAT_MACROS
    __STDC_LIMIT_MACROS
    __STDC_CONSTANT_MACROS
)

target_compile_options(uam-nx PRIVATE -w)
