# Run extract-text and compare its output with a file.
#
#   cmake -DCLI=<executable> -DINPUT=<pdf> -DEXPECTED=<file> -DOUTPUT=<file>
#         [-DARGUMENTS=<list>] [-DEXIT_CODE=<number>] -P run_extract_text.cmake
#
# The output goes through a file, as CMake would change the bytes of captured text.

if(NOT DEFINED EXIT_CODE)
    set(EXIT_CODE 0)
endif()

execute_process(
    COMMAND "${CLI}" extract-text "${INPUT}" -o "${OUTPUT}" ${ARGUMENTS}
    RESULT_VARIABLE result
    ERROR_VARIABLE messages
)

if(NOT result EQUAL EXIT_CODE)
    message(FATAL_ERROR "Exit code ${result} instead of ${EXIT_CODE}:\n${messages}")
endif()

# Line endings of the expected file depend on the Git configuration
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${OUTPUT}" "${EXPECTED}"
    RESULT_VARIABLE different
)

if(different)
    file(READ "${OUTPUT}" actual)
    file(READ "${EXPECTED}" expected)
    message(FATAL_ERROR "Unexpected text.\n--- expected\n${expected}\n--- actual\n${actual}")
endif()
