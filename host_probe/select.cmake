# The default Windows compiler may emit x64 even in an ARM64 Python process.
# Run a tiny, isolated native load test before committing to the compiler.
function(try_python_compiler key candidate result)
    set(work "${CMAKE_BINARY_DIR}/probe-${key}")
    set(options "")
    if(candidate)
        list(APPEND options "-DCMAKE_C_COMPILER:FILEPATH=${candidate}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_SOURCE_DIR}/host_probe"
        -B "${work}" -G "${CMAKE_GENERATOR}"
        "-DCMAKE_MAKE_PROGRAM:FILEPATH=${CMAKE_MAKE_PROGRAM}" -DCMAKE_BUILD_TYPE=Release
        ${options} RESULT_VARIABLE status OUTPUT_VARIABLE log ERROR_VARIABLE log)
    if(status EQUAL 0)
        execute_process(COMMAND "${CMAKE_COMMAND}" --build "${work}"
                        RESULT_VARIABLE status OUTPUT_VARIABLE log ERROR_VARIABLE log)
    endif()
    if(status EQUAL 0)
        file(READ "${work}/compiler" path)
        file(READ "${work}/library" library)
        execute_process(COMMAND "${FCSTM_PYTHON}" -I -S "${CMAKE_CURRENT_SOURCE_DIR}/host_probe/load.py" "${library}"
                        RESULT_VARIABLE status OUTPUT_VARIABLE log ERROR_VARIABLE log)
        file(APPEND "${CMAKE_BINARY_DIR}/host-probe.log" "${key} ${path} ${log}\n")
    else()
        file(APPEND "${CMAKE_BINARY_DIR}/host-probe.log" "${key} compiler probe failed\n")
    endif()
    if(status EQUAL 0)
        set(${result} "${path}" PARENT_SCOPE)
    else()
        message(STATUS "Unavailable C compiler candidate ${key}. See host-probe.log")
        file(WRITE "${CMAKE_BINARY_DIR}/${key}-diagnostic.log" "${log}")
        set(${result} "" PARENT_SCOPE)
    endif()
endfunction()
