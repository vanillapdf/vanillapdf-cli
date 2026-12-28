# sign command

add_test(NAME cli_sign_help COMMAND vanillapdf-cli sign --help)
add_test(NAME cli_sign_add_help COMMAND vanillapdf-cli sign add --help)
add_test(NAME cli_sign_list_help COMMAND vanillapdf-cli sign list --help)
add_test(NAME cli_sign_verify_help COMMAND vanillapdf-cli sign verify --help)

add_test(NAME cli_sign_no_subcommand COMMAND vanillapdf-cli sign)
set_tests_properties(cli_sign_no_subcommand PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_sign_add_no_args COMMAND vanillapdf-cli sign add)
set_tests_properties(cli_sign_add_no_args PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_sign_list_no_args COMMAND vanillapdf-cli sign list)
set_tests_properties(cli_sign_list_no_args PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_sign_verify_no_args COMMAND vanillapdf-cli sign verify)
set_tests_properties(cli_sign_verify_no_args PROPERTIES WILL_FAIL TRUE)

set(SIGN_TEST_KEY "${CLI_FIXTURES}/test.p12")

# Invalid digest value is rejected before the document is opened
add_test(NAME cli_sign_add_invalid_digest
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_invalid_digest.pdf"
            -k "${SIGN_TEST_KEY}" --digest bogus)
set_tests_properties(cli_sign_add_invalid_digest PROPERTIES WILL_FAIL TRUE)

# Each supported digest should produce a signed output
add_test(NAME cli_sign_add_sha256
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_sha256.pdf"
            -k "${SIGN_TEST_KEY}")

add_test(NAME cli_sign_add_sha512
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_sha512.pdf"
            -k "${SIGN_TEST_KEY}" --digest sha512)

add_test(NAME cli_sign_add_sha384
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_sha384.pdf"
            -k "${SIGN_TEST_KEY}" --digest sha384)

add_test(NAME cli_sign_add_sha1
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_sha1.pdf"
            -k "${SIGN_TEST_KEY}" --digest sha1)

# sign list on a freshly-signed document. Guards against a regression where a
# signature lacking optional fields (Name/Reason/...) aborted the whole listing.
add_test(NAME cli_sign_list_setup
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_list.pdf" -k "${SIGN_TEST_KEY}")
set_tests_properties(cli_sign_list_setup PROPERTIES FIXTURES_SETUP SIGNED_FOR_LIST)

add_test(NAME cli_sign_list_text
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_list.pdf")
set_tests_properties(cli_sign_list_text PROPERTIES
    FIXTURES_REQUIRED SIGNED_FOR_LIST
    PASS_REGULAR_EXPRESSION "Signatures: 1")

add_test(NAME cli_sign_list_json
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_list.pdf" --json)
set_tests_properties(cli_sign_list_json PROPERTIES
    FIXTURES_REQUIRED SIGNED_FOR_LIST
    PASS_REGULAR_EXPRESSION "\"signatures\"")

# sign add with metadata, then confirm sign list reads it back
add_test(NAME cli_sign_add_metadata_setup
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_meta.pdf" -k "${SIGN_TEST_KEY}"
            --name "Jane Smith" --reason "Approved" --location "London")
set_tests_properties(cli_sign_add_metadata_setup PROPERTIES FIXTURES_SETUP SIGNED_META)

add_test(NAME cli_sign_add_metadata_roundtrip
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_meta.pdf")
set_tests_properties(cli_sign_add_metadata_roundtrip PROPERTIES
    FIXTURES_REQUIRED SIGNED_META
    PASS_REGULAR_EXPRESSION "Name: Jane Smith")

# Text outside ASCII
add_test(NAME cli_sign_add_unicode
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_unicode.pdf" -k "${SIGN_TEST_KEY}"
            --name "José" --reason "日本語" --location "Köln")
set_tests_properties(cli_sign_add_unicode PROPERTIES FIXTURES_SETUP SIGNED_UNICODE)

add_test(NAME cli_sign_list_unicode
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_unicode.pdf")
set_tests_properties(cli_sign_list_unicode PROPERTIES
    FIXTURES_REQUIRED SIGNED_UNICODE
    PASS_REGULAR_EXPRESSION "Name: José.*Reason: 日本語.*Location: Köln")

# A document without a form has no signatures, which is not an error
add_test(NAME cli_sign_verify_unsigned COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/minimal.pdf")
add_test(NAME cli_sign_list_unsigned COMMAND vanillapdf-cli sign list "${CLI_FIXTURES}/minimal.pdf")

# The certificate of the test key is not trusted
add_test(NAME cli_sign_verify_untrusted
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_list.pdf" --no-system-certs)
set_tests_properties(cli_sign_verify_untrusted PROPERTIES
    FIXTURES_REQUIRED SIGNED_FOR_LIST WILL_FAIL TRUE)

# A file that was just signed
add_test(NAME cli_sign_verify_new_signature
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_list.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_new_signature PROPERTIES FIXTURES_REQUIRED SIGNED_FOR_LIST)

# Files written by scripts/make_sign_fixtures.py. CTest does not check the exit code when it
# matches the output, so there is a test for each.

add_test(NAME cli_sign_verify_signed
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/signed.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_signed PROPERTIES
    PASS_REGULAR_EXPRESSION "Covers whole document: yes")
add_test(NAME cli_sign_verify_signed_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/signed.pdf"
            --no-system-certs --skip-cert-validation)

add_test(NAME cli_sign_verify_added_later
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/added_later.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_added_later PROPERTIES
    PASS_REGULAR_EXPRESSION "the document was changed after the last signature")
add_test(NAME cli_sign_verify_added_later_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/added_later.pdf"
            --no-system-certs --skip-cert-validation)

add_test(NAME cli_sign_verify_changed_content
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/changed_content.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_changed_content PROPERTIES
    PASS_REGULAR_EXPRESSION "Document intact: no")
add_test(NAME cli_sign_verify_changed_content_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/changed_content.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_changed_content_exit_code PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_sign_verify_invalid_range
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/invalid_range.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_invalid_range PROPERTIES
    PASS_REGULAR_EXPRESSION "Status: MalformedSignature")
add_test(NAME cli_sign_verify_invalid_range_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/invalid_range.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_invalid_range_exit_code PROPERTIES WILL_FAIL TRUE)

# The signature field is below another field. The signature is not valid, as moving the field changed
# the file. If it was not found, the command would succeed.
add_test(NAME cli_sign_verify_nested
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/nested.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_nested PROPERTIES
    PASS_REGULAR_EXPRESSION "Signature valid: no")
add_test(NAME cli_sign_verify_nested_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/nested.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_nested_exit_code PROPERTIES WILL_FAIL TRUE)

# The parent field is also its own child
add_test(NAME cli_sign_verify_nested_loop
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/nested_loop.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_nested_loop PROPERTIES
    PASS_REGULAR_EXPRESSION "Signature valid: no")
add_test(NAME cli_sign_verify_nested_loop_exit_code
    COMMAND vanillapdf-cli sign verify "${CLI_FIXTURES}/sign/nested_loop.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_nested_loop_exit_code PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_sign_list_nested COMMAND vanillapdf-cli sign list "${CLI_FIXTURES}/sign/nested.pdf")
set_tests_properties(cli_sign_list_nested PROPERTIES PASS_REGULAR_EXPRESSION "Signatures: 1")

# A second signature keeps the first one valid
add_test(NAME cli_sign_add_second
    COMMAND vanillapdf-cli sign add "${CMAKE_BINARY_DIR}/test_sign_list.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_second.pdf" -k "${SIGN_TEST_KEY}")
set_tests_properties(cli_sign_add_second PROPERTIES
    FIXTURES_REQUIRED SIGNED_FOR_LIST FIXTURES_SETUP SIGNED_TWICE)

add_test(NAME cli_sign_list_second COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_second.pdf")
set_tests_properties(cli_sign_list_second PROPERTIES
    FIXTURES_REQUIRED SIGNED_TWICE PASS_REGULAR_EXPRESSION "Signatures: 2")

add_test(NAME cli_sign_verify_second
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_second.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_second PROPERTIES FIXTURES_REQUIRED SIGNED_TWICE)

# Control characters must not reach the terminal
string(ASCII 27 ESCAPE_CHARACTER)
add_test(NAME cli_sign_add_control
    COMMAND vanillapdf-cli sign add "${CLI_FIXTURES}/minimal.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_control.pdf" -k "${SIGN_TEST_KEY}" --name "A${ESCAPE_CHARACTER}B")
set_tests_properties(cli_sign_add_control PROPERTIES FIXTURES_SETUP SIGNED_CONTROL)

add_test(NAME cli_sign_list_control COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_control.pdf")
set_tests_properties(cli_sign_list_control PROPERTIES
    FIXTURES_REQUIRED SIGNED_CONTROL PASS_REGULAR_EXPRESSION "Name: A.x1BB")

# Encrypted documents. Encrypting a signed document breaks its signature, but it is still found.
add_test(NAME cli_sign_encrypt_signed
    COMMAND vanillapdf-cli encrypt add "${CMAKE_BINARY_DIR}/test_sign_meta.pdf"
            -o "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf" -p secret)
set_tests_properties(cli_sign_encrypt_signed PROPERTIES
    FIXTURES_REQUIRED SIGNED_META FIXTURES_SETUP SIGNED_ENCRYPTED)

add_test(NAME cli_sign_list_password
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf" --password secret)
set_tests_properties(cli_sign_list_password PROPERTIES
    FIXTURES_REQUIRED SIGNED_ENCRYPTED PASS_REGULAR_EXPRESSION "Name: Jane Smith")

add_test(NAME cli_sign_list_no_password
    COMMAND vanillapdf-cli sign list "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf")
set_tests_properties(cli_sign_list_no_password PROPERTIES
    FIXTURES_REQUIRED SIGNED_ENCRYPTED PASS_REGULAR_EXPRESSION "The document is encrypted and needs a password")

add_test(NAME cli_sign_verify_password
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf" --password secret
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_password PROPERTIES
    FIXTURES_REQUIRED SIGNED_ENCRYPTED PASS_REGULAR_EXPRESSION "Status: Invalid")

add_test(NAME cli_sign_verify_no_password
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_no_password PROPERTIES
    FIXTURES_REQUIRED SIGNED_ENCRYPTED PASS_REGULAR_EXPRESSION "The document is encrypted and needs a password")
add_test(NAME cli_sign_verify_no_password_exit_code
    COMMAND vanillapdf-cli sign verify "${CMAKE_BINARY_DIR}/test_sign_encrypted.pdf"
            --no-system-certs --skip-cert-validation)
set_tests_properties(cli_sign_verify_no_password_exit_code PROPERTIES
    FIXTURES_REQUIRED SIGNED_ENCRYPTED WILL_FAIL TRUE)
