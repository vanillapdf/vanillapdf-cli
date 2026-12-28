# pages command (uses the 3-page fixture)

add_test(NAME cli_pages_help COMMAND vanillapdf-cli pages --help)
add_test(NAME cli_pages_delete_help COMMAND vanillapdf-cli pages delete --help)
add_test(NAME cli_pages_insert_help COMMAND vanillapdf-cli pages insert --help)

add_test(NAME cli_pages_no_subcommand COMMAND vanillapdf-cli pages)
set_tests_properties(cli_pages_no_subcommand PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_pages_delete_no_args COMMAND vanillapdf-cli pages delete)
set_tests_properties(cli_pages_delete_no_args PROPERTIES WILL_FAIL TRUE)

# delete: 3 pages, remove page 2 -> 2 pages
add_test(NAME cli_pages_delete
    COMMAND vanillapdf-cli pages delete "${CLI_FIXTURES}/three_pages.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_del.pdf" -p 2)
set_tests_properties(cli_pages_delete PROPERTIES FIXTURES_SETUP PAGES_DEL)
add_test(NAME cli_pages_delete_count
    COMMAND vanillapdf-cli info "${CMAKE_BINARY_DIR}/test_pages_del.pdf")
set_tests_properties(cli_pages_delete_count PROPERTIES
    FIXTURES_REQUIRED PAGES_DEL PASS_REGULAR_EXPRESSION "Pages: 2")

# deleting every page must fail (matched on the message so a parse error can't pass it)
add_test(NAME cli_pages_delete_all
    COMMAND vanillapdf-cli pages delete "${CLI_FIXTURES}/three_pages.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_delall.pdf" -p first-last)
set_tests_properties(cli_pages_delete_all PROPERTIES
    PASS_REGULAR_EXPRESSION "Cannot delete all pages")

# delete with an exclusion: "!2" deletes every page except page 2 -> 1 page
add_test(NAME cli_pages_delete_except
    COMMAND vanillapdf-cli pages delete "${CLI_FIXTURES}/three_pages.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_delexc.pdf" -p "!2")
set_tests_properties(cli_pages_delete_except PROPERTIES FIXTURES_SETUP PAGES_DELEXC)
add_test(NAME cli_pages_delete_except_count
    COMMAND vanillapdf-cli info "${CMAKE_BINARY_DIR}/test_pages_delexc.pdf")
set_tests_properties(cli_pages_delete_except_count PROPERTIES
    FIXTURES_REQUIRED PAGES_DELEXC PASS_REGULAR_EXPRESSION "Pages: 1")

# a page past the end is an error, not a silent skip
add_test(NAME cli_pages_delete_out_of_range
    COMMAND vanillapdf-cli pages delete "${CLI_FIXTURES}/three_pages.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_deloor.pdf" -p 4)
set_tests_properties(cli_pages_delete_out_of_range PROPERTIES WILL_FAIL TRUE)

# insert: 3 pages + 1 inserted page -> 4 pages
add_test(NAME cli_pages_insert
    COMMAND vanillapdf-cli pages insert "${CLI_FIXTURES}/three_pages.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_ins.pdf" --from "${CLI_FIXTURES}/minimal.pdf" --at 2)
set_tests_properties(cli_pages_insert PROPERTIES FIXTURES_SETUP PAGES_INS)
add_test(NAME cli_pages_insert_count
    COMMAND vanillapdf-cli info "${CMAKE_BINARY_DIR}/test_pages_ins.pdf")
set_tests_properties(cli_pages_insert_count PROPERTIES
    FIXTURES_REQUIRED PAGES_INS PASS_REGULAR_EXPRESSION "Pages: 4")

# insert: the text shows that the right pages are in the right place (#88)
# Before the first page
add_test(NAME cli_pages_insert_first
    COMMAND vanillapdf-cli pages insert "${CLI_FIXTURES}/numbers.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_ins_first.pdf" --from "${CLI_FIXTURES}/letters.pdf" --at 1)
set_tests_properties(cli_pages_insert_first PROPERTIES FIXTURES_SETUP PAGES_INS_FIRST)
add_test(NAME cli_pages_insert_first_order
    COMMAND vanillapdf-cli extract-text "${CMAKE_BINARY_DIR}/test_pages_ins_first.pdf")
set_tests_properties(cli_pages_insert_first_order PROPERTIES
    FIXTURES_REQUIRED PAGES_INS_FIRST PASS_REGULAR_EXPRESSION "^A[^A-Za-z]+B[^A-Za-z]+one[^A-Za-z]+two[^A-Za-z]+three")

# Between two pages
add_test(NAME cli_pages_insert_middle
    COMMAND vanillapdf-cli pages insert "${CLI_FIXTURES}/numbers.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_ins_middle.pdf" --from "${CLI_FIXTURES}/letters.pdf" --at 2)
set_tests_properties(cli_pages_insert_middle PROPERTIES FIXTURES_SETUP PAGES_INS_MIDDLE)
add_test(NAME cli_pages_insert_middle_order
    COMMAND vanillapdf-cli extract-text "${CMAKE_BINARY_DIR}/test_pages_ins_middle.pdf")
set_tests_properties(cli_pages_insert_middle_order PROPERTIES
    FIXTURES_REQUIRED PAGES_INS_MIDDLE PASS_REGULAR_EXPRESSION "^one[^A-Za-z]+A[^A-Za-z]+B[^A-Za-z]+two[^A-Za-z]+three")

# Without a position, after the last page
add_test(NAME cli_pages_insert_end
    COMMAND vanillapdf-cli pages insert "${CLI_FIXTURES}/numbers.pdf"
            -o "${CMAKE_BINARY_DIR}/test_pages_ins_end.pdf" --from "${CLI_FIXTURES}/letters.pdf")
set_tests_properties(cli_pages_insert_end PROPERTIES FIXTURES_SETUP PAGES_INS_END)
add_test(NAME cli_pages_insert_end_order
    COMMAND vanillapdf-cli extract-text "${CMAKE_BINARY_DIR}/test_pages_ins_end.pdf")
set_tests_properties(cli_pages_insert_end_order PROPERTIES
    FIXTURES_REQUIRED PAGES_INS_END PASS_REGULAR_EXPRESSION "^one[^A-Za-z]+two[^A-Za-z]+three[^A-Za-z]+A[^A-Za-z]+B")
