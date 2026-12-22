# Run a command that writes onto one of its inputs, and check that it refuses to and
# leaves the file as it was.
#
# CLI        the vanillapdf-cli executable
# INPUT      the file to use, of which a copy is made
# COPY       where to put the copy
# ARGUMENTS  the command line, in which COPY is written in full

file(REMOVE "${COPY}")
configure_file("${INPUT}" "${COPY}" COPYONLY)
file(SHA256 "${COPY}" hash_before)

execute_process(
    COMMAND "${CLI}" ${ARGUMENTS}
    RESULT_VARIABLE exit_code
    ERROR_VARIABLE error_output
    TIMEOUT 60)

file(SHA256 "${COPY}" hash_after)
if(NOT hash_before STREQUAL hash_after)
    message(FATAL_ERROR "The input file was changed")
endif()

if(NOT exit_code EQUAL 1)
    message(FATAL_ERROR "Expected exit code 1, got ${exit_code}")
endif()

if(NOT error_output MATCHES "The output file is the input file")
    message(FATAL_ERROR "Unexpected error output: ${error_output}")
endif()
