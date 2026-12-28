# info command

add_test(NAME cli_info_help COMMAND vanillapdf-cli info --help)

add_test(NAME cli_info_no_input COMMAND vanillapdf-cli info)
set_tests_properties(cli_info_no_input PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_info_minimal COMMAND vanillapdf-cli info "${CLI_FIXTURES}/minimal.pdf")
set_tests_properties(cli_info_minimal PROPERTIES PASS_REGULAR_EXPRESSION "Pages: 1")

add_test(NAME cli_info_minimal_json COMMAND vanillapdf-cli info "${CLI_FIXTURES}/minimal.pdf" --json)
set_tests_properties(cli_info_minimal_json PROPERTIES PASS_REGULAR_EXPRESSION "\"pages\": 1")

# The title has a byte that is not valid UTF-8, which JSON does not allow. The file is
# written by scripts/make_info_fixtures.py.
add_test(NAME cli_info_invalid_title_json
    COMMAND vanillapdf-cli info "${CLI_FIXTURES}/invalid_title.pdf" --json)
set_tests_properties(cli_info_invalid_title_json PROPERTIES PASS_REGULAR_EXPRESSION "\"title\": \"A�B\"")

# The title is there, but empty. Written by the same script.
add_test(NAME cli_info_empty_title COMMAND vanillapdf-cli info "${CLI_FIXTURES}/empty_title.pdf")
add_test(NAME cli_info_empty_title_json COMMAND vanillapdf-cli info "${CLI_FIXTURES}/empty_title.pdf" --json)
set_tests_properties(cli_info_empty_title_json PROPERTIES PASS_REGULAR_EXPRESSION "\"title\": \"\"")
