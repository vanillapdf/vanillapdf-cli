# validate command

add_test(NAME cli_validate_help COMMAND vanillapdf-cli validate --help)

add_test(NAME cli_validate_no_args COMMAND vanillapdf-cli validate)
set_tests_properties(cli_validate_no_args PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_validate_minimal COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/minimal.pdf")
add_test(NAME cli_validate_minimal_json COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/minimal.pdf" --json)
add_test(NAME cli_validate_minimal_strict COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/minimal.pdf" --strict)

# Files with an issue, written by scripts/make_validate_fixtures.py

# The issue does not belong to an object. It is a warning, so the command succeeds without --strict.
add_test(NAME cli_validate_wrong_size
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_size.pdf")
set_tests_properties(cli_validate_wrong_size PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[Warning\\] TrailerSizeMismatch \\(202\\)")
add_test(NAME cli_validate_wrong_size_exit_code
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_size.pdf")

add_test(NAME cli_validate_wrong_size_json
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_size.pdf" --json)
set_tests_properties(cli_validate_wrong_size_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"name\": \"TrailerSizeMismatch\"")

add_test(NAME cli_validate_wrong_size_strict
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_size.pdf" --strict)
set_tests_properties(cli_validate_wrong_size_strict PROPERTIES WILL_FAIL TRUE)

# The issue belongs to object 3
add_test(NAME cli_validate_wrong_offset
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_offset.pdf")
set_tests_properties(cli_validate_wrong_offset PROPERTIES
    PASS_REGULAR_EXPRESSION "\\(object 3 0 R\\)")
add_test(NAME cli_validate_wrong_offset_json
    COMMAND vanillapdf-cli validate "${CLI_FIXTURES}/validate/wrong_offset.pdf" --json)
set_tests_properties(cli_validate_wrong_offset_json PROPERTIES PASS_REGULAR_EXPRESSION "\"object\": 3")
