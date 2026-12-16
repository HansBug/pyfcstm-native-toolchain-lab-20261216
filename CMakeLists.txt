cmake_minimum_required(VERSION 3.28...3.31)
project(CompiledController LANGUAGES NONE)

# Each compiler request owns a fresh, private CMake build tree.
set(FCSTM_MODE auto CACHE STRING "auto, system, or zig")
set_property(CACHE FCSTM_MODE PROPERTY STRINGS auto system zig)
set(FCSTM_ZIG "" CACHE FILEPATH "Path to Zig in the calling Python environment")
set(pip_zig "${FCSTM_ZIG}")
if(NOT FCSTM_MODE MATCHES "^(auto|system|zig)$")
    message(FATAL_ERROR "Expected FCSTM_MODE=auto, system or zig")
endif()

# Keep the initial decision when CMake regenerates the same tree for Ninja.
if(DEFINED FCSTM_SELECTED)
    set(origin "${FCSTM_SELECTED}")
elseif(FCSTM_MODE STREQUAL "zig")
    if(CMAKE_TOOLCHAIN_FILE OR DEFINED CMAKE_C_COMPILER)
        message(FATAL_ERROR "Choose either explicit Zig or a CMake compiler/toolchain")
    endif()
    set(origin explicit-zig)
elseif(DEFINED CMAKE_C_COMPILER OR CMAKE_TOOLCHAIN_FILE OR NOT "$ENV{CC}" STREQUAL "")
    # CMake must report an invalid explicit selection. Never hide it with Zig.
    set(origin explicit)
elseif(FCSTM_MODE STREQUAL "system")
    set(origin system-only)
else()
    include(CheckLanguage)
    check_language(C)
    if(CMAKE_C_COMPILER)
        set(origin system-auto)
    else()
        set(origin pip-zig-fallback)
    endif()
endif()

if(origin MATCHES "^(explicit-zig|pip-zig-fallback)$" AND NOT DEFINED FCSTM_SELECTED)
    if(NOT IS_ABSOLUTE "${pip_zig}" OR NOT EXISTS "${pip_zig}")
        message(FATAL_ERROR
            "No usable compiler for this request. Supply a C toolchain or install ziglang in this Python environment.")
    endif()
    # check_language() caches NOTFOUND. Replace this one entry before C is enabled.
    unset(CMAKE_C_COMPILER CACHE)
    unset(CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER "${pip_zig};cc" CACHE STRING "C compiler and required subcommand")
    string(APPEND CMAKE_C_FLAGS_INIT " -O3 -g0 -ffp-contract=off -fno-strict-aliasing")
endif()

message(STATUS "FCSTM selection = ${origin}")
enable_language(C)
set(FCSTM_SELECTED "${origin}" CACHE INTERNAL "Compiler selection for this build directory")
message(STATUS "FCSTM C driver = ${CMAKE_C_COMPILER} ${CMAKE_C_COMPILER_ARG1}")

file(WRITE "${CMAKE_BINARY_DIR}/identity.txt"
    "${origin}\n${CMAKE_C_COMPILER}\n${CMAKE_C_COMPILER_ARG1}\n"
    "${CMAKE_C_COMPILER_ID}\n${CMAKE_C_COMPILER_VERSION}\n"
    "${CMAKE_C_COMPILER_FRONTEND_VARIANT}\n${CMAKE_SYSTEM_NAME}\n"
    "${CMAKE_SYSTEM_PROCESSOR}\n${CMAKE_SIZEOF_VOID_P}\n")

function(native_target target)
    if(MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        set_property(TARGET ${target} PROPERTY C_STANDARD 11)
        target_compile_options(${target} PRIVATE /O2 /fp:precise /utf-8)
    else()
        set_property(TARGET ${target} PROPERTY C_STANDARD 99)
        target_compile_options(${target} PRIVATE -O3 -g0 -ffp-contract=off -fno-strict-aliasing -fvisibility=hidden)
    endif()
    if(NOT WIN32)
        target_link_libraries(${target} PRIVATE m)
    endif()
    set_target_properties(${target} PROPERTIES C_STANDARD_REQUIRED YES C_EXTENSIONS NO PREFIX "" NO_SONAME YES)
    target_compile_options(${target} PRIVATE ${FCSTM_COMPILE_OPTIONS})
    target_link_options(${target} PRIVATE ${FCSTM_LINK_OPTIONS})
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/${target}-path.txt" CONTENT "$<TARGET_FILE:${target}>")
endfunction()

add_library(model SHARED model/combined.c)
native_target(model)
