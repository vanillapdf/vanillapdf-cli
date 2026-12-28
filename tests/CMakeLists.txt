# Unit tests (GoogleTest). Add new unit-test sources to this single executable.
find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# The parts of the text extraction that do not use the C API, so that tests can build
# them without vanillapdf
set(TEXT_PARSER_SOURCES
    ${CMAKE_SOURCE_DIR}/src/text/content/matrix.cpp
    ${CMAKE_SOURCE_DIR}/src/text/content/page_text.cpp
    ${CMAKE_SOURCE_DIR}/src/text/content/text_renderer.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/advance_map.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/byte_reader.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_charset.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_dictionary_reader.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_font_program.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_index.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_strings_data.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cff_top_dictionary.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/character_code.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cid_map.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cmap.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cmap_parser.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/cmap_tokenizer.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/codespace.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/encoding_tables.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/encoding_tables_data.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/font_metrics.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/font_metrics_data.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/glyph_list.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/glyph_list_data.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/predefined_cmaps.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/type1_font_program.cpp
    ${CMAKE_SOURCE_DIR}/src/text/fonts/unicode_map.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/character_grid.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/duplicate_glyph_filter.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/glyph_transition.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/physical_layout_formatter.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/reading_order_formatter.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/segment_builder.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/span_builder.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/text_glyph.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/text_line.cpp
    ${CMAKE_SOURCE_DIR}/src/text/layout/text_row.cpp
    ${CMAKE_SOURCE_DIR}/src/text/output/json_text_writer.cpp
    ${CMAKE_SOURCE_DIR}/src/text/output/plain_text_writer.cpp
    ${CMAKE_SOURCE_DIR}/src/text/output/text_writer_base.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/json.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/json_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/number_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/unicode_utils.cpp
)

add_executable(unit_tests
    unit/byte_range_utils_test.cpp
    unit/cff_test.cpp
    unit/cmap_parser_test.cpp
    unit/cmap_test.cpp
    unit/cmap_tokenizer_test.cpp
    unit/code_maps_test.cpp
    unit/codespace_test.cpp
    unit/font_program_test.cpp
    unit/json_test.cpp
    unit/json_utils_test.cpp
    unit/layout_parts_test.cpp
    unit/layout_test.cpp
    unit/math_utils_test.cpp
    unit/number_utils_test.cpp
    unit/page_range_test.cpp
    unit/predefined_cmaps_test.cpp
    unit/signature_coverage_utils_test.cpp
    unit/text_renderer_test.cpp
    unit/text_tables_test.cpp
    unit/text_writer_test.cpp
    unit/unicode_utils_test.cpp
    unit/verification_report_test.cpp
    ${CMAKE_SOURCE_DIR}/src/signature/byte_range_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/signature/signature_coverage_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/signature/verification_report.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/page_range.cpp
    ${TEXT_PARSER_SOURCES}
)
target_link_libraries(unit_tests PRIVATE GTest::gtest_main fmt::fmt nlohmann_json::nlohmann_json)
target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
vanillapdf_cli_configure_msvc_runtime(unit_tests)
gtest_discover_tests(unit_tests)

if(VANILLAPDF_CLI_ENABLE_FUZZING)
    add_subdirectory(fuzz)
endif()

# CLI integration tests using CTest.
#
# Per-command tests live in cmake/<command>.cmake and are included below. Shared
# fixtures are referenced through CLI_FIXTURES. Cross-file CTest fixture
# dependencies (e.g. metadata's encrypted tests reuse ENCRYPTED_AES256 from
# encrypt.cmake) are resolved by name, so include order does not matter.
set(CLI_FIXTURES "${CMAKE_CURRENT_LIST_DIR}/fixtures")

# Application-level tests (no subcommand)
add_test(NAME cli_version COMMAND vanillapdf-cli --version)
add_test(NAME cli_help COMMAND vanillapdf-cli --help)

# Informational flags must fire standalone (no subcommand) and print their content.
# The regex guards against the callback silently not running (e.g. if it were
# evaluated after the require_subcommand check instead of on parse).
add_test(NAME cli_copyright COMMAND vanillapdf-cli --copyright)
set_tests_properties(cli_copyright PROPERTIES PASS_REGULAR_EXPRESSION "Apache License")

add_test(NAME cli_about COMMAND vanillapdf-cli --about)
set_tests_properties(cli_about PROPERTIES PASS_REGULAR_EXPRESSION "github.com/sponsors/vanillapdf")

# Missing required args should fail
add_test(NAME cli_no_args COMMAND vanillapdf-cli)
set_tests_properties(cli_no_args PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli_unknown_subcommand COMMAND vanillapdf-cli nonexistent)
set_tests_properties(cli_unknown_subcommand PROPERTIES WILL_FAIL TRUE)

# Per-command tests
include(${CMAKE_CURRENT_LIST_DIR}/cmake/info.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/metadata.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/merge.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/split.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/pages.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/rotate.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/compress.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/encrypt.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/extract_text.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/sign.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/validate.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/output_path.cmake)
