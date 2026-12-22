# Every command that writes a file must refuse to write it over one of its inputs

# Run a command on a copy of an input, whose path is given to it as <copy>.
#
#   add_onto_input_test(<name> <input> <argument>...)
function(add_onto_input_test name input)
    set(copy "${CMAKE_BINARY_DIR}/test_onto_input_${name}")
    string(REPLACE "<copy>" "${copy}" arguments "${ARGN}")

    add_test(NAME cli_onto_input_${name}
        COMMAND ${CMAKE_COMMAND}
            "-DCLI=$<TARGET_FILE:vanillapdf-cli>"
            "-DINPUT=${CLI_FIXTURES}/${input}"
            "-DCOPY=${copy}"
            "-DARGUMENTS=${arguments}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/run_onto_input.cmake")
endfunction()

set(ONTO_INPUT_OTHER "${CLI_FIXTURES}/minimal.pdf")

add_onto_input_test(compress minimal.pdf compress <copy> -o <copy>)
add_onto_input_test(encrypt_add minimal.pdf encrypt add <copy> -o <copy> -p secret)
add_onto_input_test(encrypt_remove minimal.pdf encrypt remove <copy> -o <copy> -p secret)
add_onto_input_test(extract_text minimal.pdf extract-text <copy> -o <copy>)
add_onto_input_test(merge_first minimal.pdf merge <copy> "${ONTO_INPUT_OTHER}" -o <copy>)
add_onto_input_test(merge_last minimal.pdf merge "${ONTO_INPUT_OTHER}" <copy> -o <copy>)
add_onto_input_test(metadata_set minimal.pdf metadata set <copy> -o <copy> --title Test)
add_onto_input_test(pages_delete minimal.pdf pages delete <copy> -o <copy> -p 1)
add_onto_input_test(pages_insert minimal.pdf pages insert <copy> -o <copy> --from "${ONTO_INPUT_OTHER}")
add_onto_input_test(pages_insert_from minimal.pdf pages insert "${ONTO_INPUT_OTHER}" -o <copy> --from <copy>)
add_onto_input_test(rotate minimal.pdf rotate <copy> -o <copy> -a 90)
add_onto_input_test(sign_add minimal.pdf sign add <copy> -o <copy> -k "${CLI_FIXTURES}/test.p12")
add_onto_input_test(sign_add_key test.p12 sign add "${ONTO_INPUT_OTHER}" -o <copy> -k <copy>)
add_onto_input_test(split minimal.pdf split <copy> -o <copy>)

# The same file under another path
add_onto_input_test(other_spelling minimal.pdf
    compress <copy> -o "${CMAKE_BINARY_DIR}/tests/../test_onto_input_other_spelling")
