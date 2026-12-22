# extract-text command

add_test(NAME cli_extract_text_help COMMAND vanillapdf-cli extract-text --help)

add_test(NAME cli_extract_text_no_input COMMAND vanillapdf-cli extract-text)
set_tests_properties(cli_extract_text_no_input PROPERTIES WILL_FAIL TRUE)

# Extract fixtures/text/<fixture>.pdf and compare with fixtures/text/<expected>.
# The PDF files are written by scripts/make_text_fixtures.py.
#
#   add_extract_text_test(<name> <fixture> <expected> [EXIT_CODE <number>] [ARGUMENTS <argument>...])
function(add_extract_text_test name fixture expected)
    cmake_parse_arguments(TEST "" "EXIT_CODE" "ARGUMENTS" ${ARGN})
    if(NOT DEFINED TEST_EXIT_CODE)
        set(TEST_EXIT_CODE 0)
    endif()

    add_test(NAME cli_extract_text_${name}
        COMMAND ${CMAKE_COMMAND}
            "-DCLI=$<TARGET_FILE:vanillapdf-cli>"
            "-DINPUT=${CLI_FIXTURES}/text/${fixture}.pdf"
            "-DEXPECTED=${CLI_FIXTURES}/text/${expected}"
            "-DOUTPUT=${CMAKE_BINARY_DIR}/test_extract_text_${name}.txt"
            "-DARGUMENTS=${TEST_ARGUMENTS}"
            "-DEXIT_CODE=${TEST_EXIT_CODE}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/run_extract_text.cmake")
endfunction()

# Fonts and encodings
add_extract_text_test(standard_font standard_font standard_font.txt)
add_extract_text_test(differences differences differences.txt)
add_extract_text_test(built_in_encoding built_in_encoding built_in_encoding.txt)
add_extract_text_test(to_unicode_simple to_unicode_simple to_unicode_simple.txt)
add_extract_text_test(identity_h identity_h identity_h.txt)
add_extract_text_test(unicode_cmap unicode_cmap unicode_cmap.txt)
add_extract_text_test(type3 type3 type3.txt)

# Page content
add_extract_text_test(forms forms forms.txt)
add_extract_text_test(rotated rotated rotated.txt)
add_extract_text_test(drawing_modes drawing_modes drawing_modes.txt)

# Output formats
add_extract_text_test(columns columns columns.txt)
add_extract_text_test(columns_layout columns columns_layout.txt ARGUMENTS --layout)
add_extract_text_test(json rotated rotated.json ARGUMENTS --json)

# The second page is broken: the others are still written, but the command fails
add_extract_text_test(broken_page pages pages.txt EXIT_CODE 1)
add_extract_text_test(broken_page_json pages pages.json EXIT_CODE 1 ARGUMENTS --json)
add_extract_text_test(page_range pages first_page.txt ARGUMENTS -p 1)

add_test(NAME cli_extract_text_broken_page_warning
    COMMAND vanillapdf-cli extract-text "${CLI_FIXTURES}/text/pages.pdf")
set_tests_properties(cli_extract_text_broken_page_warning PROPERTIES
    PASS_REGULAR_EXPRESSION "Warning: page 2: Failed to parse content")

add_test(NAME cli_extract_text_verbose
    COMMAND vanillapdf-cli -v extract-text "${CLI_FIXTURES}/text/differences.pdf")
set_tests_properties(cli_extract_text_verbose PROPERTIES
    PASS_REGULAR_EXPRESSION "Font Custom: 6 characters, 1 without a Unicode value")

add_test(NAME cli_extract_text_onto_input
    COMMAND vanillapdf-cli extract-text "${CLI_FIXTURES}/text/pages.pdf" -o "${CLI_FIXTURES}/text/pages.pdf")
set_tests_properties(cli_extract_text_onto_input PROPERTIES
    PASS_REGULAR_EXPRESSION "The output file is the input file")

# Small files that expand to an unreasonable amount of work
add_extract_text_test(form_bomb form_bomb form_bomb.txt EXIT_CODE 1)
add_extract_text_test(repeated_widths repeated_widths repeated_widths.txt EXIT_CODE 1)
add_extract_text_test(long_character long_character long_character.txt)
add_extract_text_test(broken_form_bomb broken_form_bomb broken_form_bomb.txt EXIT_CODE 1)
add_extract_text_test(damaged_form damaged_form damaged_form.txt)
set_tests_properties(cli_extract_text_form_bomb cli_extract_text_broken_form_bomb PROPERTIES TIMEOUT 120)

add_test(NAME cli_extract_text_missing_pages
    COMMAND vanillapdf-cli extract-text "${CLI_FIXTURES}/text/missing_pages.pdf")
set_tests_properties(cli_extract_text_missing_pages PROPERTIES
    TIMEOUT 120 PASS_REGULAR_EXPRESSION "Warning: page 102: Too many pages are missing")

# A title with a shadow is printed once
add_extract_text_test(shadow shadow shadow.txt)

# Valid JSON even for a page too large to round its size
add_extract_text_test(huge_page huge_page huge_page.json ARGUMENTS --json)

# Names from the document must not control the terminal
add_test(NAME cli_extract_text_control_characters_warning
    COMMAND vanillapdf-cli extract-text "${CLI_FIXTURES}/text/control_characters.pdf")
set_tests_properties(cli_extract_text_control_characters_warning PROPERTIES
    PASS_REGULAR_EXPRESSION "Failed to read form Form.x1B.2J")

add_test(NAME cli_extract_text_control_characters_font
    COMMAND vanillapdf-cli -v extract-text "${CLI_FIXTURES}/text/control_characters.pdf")
set_tests_properties(cli_extract_text_control_characters_font PROPERTIES
    PASS_REGULAR_EXPRESSION "Font Font.x1B.2J: 4 characters")

# Encrypted input
add_test(NAME cli_extract_text_encrypt
    COMMAND vanillapdf-cli encrypt add "${CLI_FIXTURES}/text/standard_font.pdf"
            -o "${CMAKE_BINARY_DIR}/test_extract_text_encrypted.pdf" -p secret)
set_tests_properties(cli_extract_text_encrypt PROPERTIES FIXTURES_SETUP EXTRACT_TEXT_ENCRYPTED)

add_test(NAME cli_extract_text_encrypted
    COMMAND vanillapdf-cli extract-text "${CMAKE_BINARY_DIR}/test_extract_text_encrypted.pdf" --password secret)
set_tests_properties(cli_extract_text_encrypted PROPERTIES
    FIXTURES_REQUIRED EXTRACT_TEXT_ENCRYPTED PASS_REGULAR_EXPRESSION "Hello world")

add_test(NAME cli_extract_text_wrong_password
    COMMAND vanillapdf-cli extract-text "${CMAKE_BINARY_DIR}/test_extract_text_encrypted.pdf" --password wrong)
set_tests_properties(cli_extract_text_wrong_password PROPERTIES
    FIXTURES_REQUIRED EXTRACT_TEXT_ENCRYPTED PASS_REGULAR_EXPRESSION "Failed to set password")
