# Every command must refuse to write over one of its inputs. If one does not, it damages
# the fixture, which "git restore tests/fixtures" brings back.
set(INPUT "${CLI_FIXTURES}/minimal.pdf")
set(KEY "${CLI_FIXTURES}/test.p12")
set(OTHER "${CLI_FIXTURES}/text/columns.pdf")

add_test(NAME cli_compress_onto_input COMMAND vanillapdf-cli compress "${INPUT}" -o "${INPUT}")
add_test(NAME cli_encrypt_add_onto_input COMMAND vanillapdf-cli encrypt add "${INPUT}" -o "${INPUT}" -p secret)
add_test(NAME cli_encrypt_remove_onto_input COMMAND vanillapdf-cli encrypt remove "${INPUT}" -o "${INPUT}" -p secret)
add_test(NAME cli_extract_text_onto_input COMMAND vanillapdf-cli extract-text "${INPUT}" -o "${INPUT}")
add_test(NAME cli_merge_onto_first_input COMMAND vanillapdf-cli merge "${INPUT}" "${OTHER}" -o "${INPUT}")
add_test(NAME cli_merge_onto_last_input COMMAND vanillapdf-cli merge "${OTHER}" "${INPUT}" -o "${INPUT}")
add_test(NAME cli_metadata_set_onto_input COMMAND vanillapdf-cli metadata set "${INPUT}" -o "${INPUT}" --title Test)
add_test(NAME cli_pages_delete_onto_input COMMAND vanillapdf-cli pages delete "${INPUT}" -o "${INPUT}" -p 1)
add_test(NAME cli_pages_insert_onto_input COMMAND vanillapdf-cli pages insert "${INPUT}" -o "${INPUT}" --from "${OTHER}")
add_test(NAME cli_pages_insert_onto_source COMMAND vanillapdf-cli pages insert "${OTHER}" -o "${INPUT}" --from "${INPUT}")
add_test(NAME cli_rotate_onto_input COMMAND vanillapdf-cli rotate "${INPUT}" -o "${INPUT}" -a 90)
add_test(NAME cli_sign_add_onto_input COMMAND vanillapdf-cli sign add "${INPUT}" -o "${INPUT}" -k "${KEY}")
add_test(NAME cli_sign_add_onto_key COMMAND vanillapdf-cli sign add "${INPUT}" -o "${KEY}" -k "${KEY}")
add_test(NAME cli_split_onto_input COMMAND vanillapdf-cli split "${INPUT}" -o "${INPUT}")

# The same file under another path
add_test(NAME cli_split_onto_other_spelling
    COMMAND vanillapdf-cli split "${INPUT}" -o "${CLI_FIXTURES}/text/../minimal.pdf")

set_tests_properties(
    cli_compress_onto_input
    cli_encrypt_add_onto_input
    cli_encrypt_remove_onto_input
    cli_extract_text_onto_input
    cli_merge_onto_first_input
    cli_merge_onto_last_input
    cli_metadata_set_onto_input
    cli_pages_delete_onto_input
    cli_pages_insert_onto_input
    cli_pages_insert_onto_source
    cli_rotate_onto_input
    cli_sign_add_onto_input
    cli_sign_add_onto_key
    cli_split_onto_input
    cli_split_onto_other_spelling
    PROPERTIES PASS_REGULAR_EXPRESSION "The output file is the input file")

# CTest ignores the exit code when it checks the message, so this is a test of its own.
# One is enough, as all commands report errors in the same place.
add_test(NAME cli_split_onto_input_exit_code COMMAND vanillapdf-cli split "${INPUT}" -o "${INPUT}")
set_tests_properties(cli_split_onto_input_exit_code PROPERTIES WILL_FAIL TRUE)
