# The pip Zig distribution has a known native invocation. CMake still owns selection and the graph.
if(FCSTM_LINK_OPTIONS OR FCSTM_COMPILE_OPTIONS OR CMAKE_C_COMPILER_LAUNCHER OR CMAKE_TOOLCHAIN_FILE
   OR NOT "$ENV{CFLAGS}" STREQUAL "" OR NOT "$ENV{LDFLAGS}" STREQUAL "")
    message(FATAL_ERROR "Use the normal native target for custom flags, SDKs and launchers")
endif()
set(args -O3 -g0 -ffp-contract=off -fno-strict-aliasing -std=c99 -fvisibility=hidden -DNDEBUG)
set(libs "")
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(out "quick.dll")
    list(APPEND args -shared "-DREQUIRE_${FCSTM_PY_ARCH}=1")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(out "quick.dylib")
    list(APPEND args -dynamiclib -fPIC)
    if(CMAKE_OSX_SYSROOT)
        list(APPEND args -isysroot "${CMAKE_OSX_SYSROOT}")
    endif()
    set(libs -lm)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(out "quick.so")
    list(APPEND args -shared -fPIC)
    set(libs -lm)
else()
    message(FATAL_ERROR "Unsupported one-command target")
endif()
add_custom_command(OUTPUT "${out}"
    COMMAND "${pip_zig}" cc ${args} "${CMAKE_CURRENT_SOURCE_DIR}/workload.c" -o "${out}" ${libs}
    DEPENDS "${pip_zig}" workload.c model/machine.c model/machine.h model/bridge.h
        model/combined.c model/controller.c model/entry.c
    VERBATIM)
add_custom_target(model DEPENDS "${out}")
set(FCSTM_SELECTED "${origin}" CACHE INTERNAL "Compiler selection for this build directory")
file(WRITE "${CMAKE_BINARY_DIR}/model-path.txt" "${CMAKE_BINARY_DIR}/${out}")
file(WRITE "${CMAKE_BINARY_DIR}/identity.txt" "${origin}\n${pip_zig}\ncc\nZig\n")
