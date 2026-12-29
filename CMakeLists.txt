cmake_minimum_required(VERSION 3.20)

# Dependency management options — declared before project() so that
# vcpkg_init.cmake can configure the toolchain before compiler detection.
#
# VANILLAPDF_CLI_INTERNAL_VCPKG: When ON (default), vcpkg provides cli11 and
#   vanillapdf's transitive dependencies. If CMAKE_TOOLCHAIN_FILE is not set,
#   vcpkg is bootstrapped automatically. Set to OFF when all dependencies are
#   provided by the system (deb/rpm/brew/snap).
option(VANILLAPDF_CLI_INTERNAL_VCPKG "Enable internal vcpkg dependency management" ON)

# VANILLAPDF_CLI_EXTERNAL_CLI11: When OFF (default), CLI11 is provided by vcpkg.
#   Set to ON to use CLI11 from the system or a package manager.
option(VANILLAPDF_CLI_EXTERNAL_CLI11 "Use CLI11 from the system or a package manager" OFF)

# VANILLAPDF_CLI_EXTERNAL_FMT: When OFF (default), fmt is provided by vcpkg.
#   Set to ON to use fmt from the system or a package manager.
option(VANILLAPDF_CLI_EXTERNAL_FMT "Use fmt from the system or a package manager" OFF)

# VANILLAPDF_CLI_EXTERNAL_NLOHMANN_JSON: When OFF (default), nlohmann-json is provided by vcpkg.
#   Set to ON to use nlohmann-json from the system or a package manager.
option(VANILLAPDF_CLI_EXTERNAL_NLOHMANN_JSON "Use nlohmann-json from the system or a package manager" OFF)

# Off by default: a plain source/package build needs neither the tests nor
# their GoogleTest dependency. CI and the dev presets turn it on. Declared
# before vcpkg_init so GoogleTest is only requested from vcpkg when enabled.
option(VANILLAPDF_CLI_ENABLE_TESTS "Build tests" OFF)

# Fuzz tests of the font parsers, see tests/fuzz. Requires VANILLAPDF_CLI_ENABLE_TESTS.
option(VANILLAPDF_CLI_ENABLE_FUZZING "Build fuzz tests (requires Clang or Visual Studio)" OFF)

include(cmake/vcpkg_init.cmake)

project(vanillapdf-cli
    VERSION 0.1.0
    DESCRIPTION "Command-line toolkit for PDF processing, validation and digital signatures"
    HOMEPAGE_URL "https://github.com/vanillapdf/vanillapdf-cli"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Match a target's MSVC runtime (CRT) to the dependencies. vanillapdf configures
# its own targets from VANILLAPDF_USE_STATIC_CRT; apply the same choice to our
# targets so a static build (/MT) does not mismatch the static-CRT dependencies
# with LNK2038. Mirrors vanillapdf's vanillapdf_configure_msvc_runtime().
function(vanillapdf_cli_configure_msvc_runtime target)
    if(MSVC AND VANILLAPDF_USE_STATIC_CRT)
        set_target_properties(${target} PROPERTIES
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
    endif()
endfunction()

# vanillapdf
include(cmake/vanillapdf.cmake)

# CLI11
find_package(CLI11 REQUIRED)

# fmt
find_package(fmt CONFIG REQUIRED)

# nlohmann-json
find_package(nlohmann_json CONFIG REQUIRED)

# Executable
add_executable(vanillapdf-cli
    src/main.cpp
    src/commands/commands.h
    src/commands/info.cpp
    src/commands/metadata.cpp
    src/commands/merge.cpp
    src/commands/split.cpp
    src/commands/pages.cpp
    src/commands/rotate.cpp
    src/commands/compress.cpp
    src/commands/encrypt.cpp
    src/commands/extract_text.cpp
    src/commands/sign.cpp
    src/commands/validate.cpp
    src/signature/byte_range_utils.h
    src/signature/byte_range_utils.cpp
    src/signature/signature_coverage.h
    src/signature/signature_coverage_utils.h
    src/signature/signature_coverage_utils.cpp
    src/signature/signature_field_finder.h
    src/signature/signature_field_finder.cpp
    src/signature/signature_verifier.h
    src/signature/signature_verifier.cpp
    src/signature/signed_range.h
    src/signature/verification_report.h
    src/signature/verification_report.cpp
    src/signature/verification_status.h
    src/signature/verified_signature.h
    src/utils/encoding.h
    src/utils/encoding.cpp
    src/utils/error.h
    src/utils/error.cpp
    src/utils/handle_guard.h
    src/utils/input_document.h
    src/utils/input_document.cpp
    src/utils/json_utils.h
    src/utils/json_utils.cpp
    src/utils/math_utils.h
    src/utils/number_utils.h
    src/utils/number_utils.cpp
    src/utils/object_utils.h
    src/utils/object_utils.cpp
    src/utils/output_path.h
    src/utils/output_path.cpp
    src/utils/page_range.h
    src/utils/page_range.cpp
    src/utils/text_string_utils.h
    src/utils/text_string_utils.cpp
    src/utils/unicode_utils.h
    src/utils/unicode_utils.cpp
    src/text/content/content_interpreter.h
    src/text/content/content_interpreter.cpp
    src/text/content/content_resources.h
    src/text/content/content_resources.cpp
    src/text/content/font_cache.h
    src/text/content/font_cache.cpp
    src/text/content/graphics_state.h
    src/text/content/matrix.h
    src/text/content/matrix.cpp
    src/text/content/operation_operands.h
    src/text/content/operation_operands.cpp
    src/text/content/page_geometry.h
    src/text/content/page_geometry.cpp
    src/text/content/page_text.h
    src/text/content/page_text.cpp
    src/text/content/page_text_extractor.h
    src/text/content/page_text_extractor.cpp
    src/text/content/text_renderer.h
    src/text/content/text_renderer.cpp
    src/text/extraction_limits.h
    src/text/fonts/advance_map.h
    src/text/fonts/advance_map.cpp
    src/text/fonts/byte_reader.h
    src/text/fonts/byte_reader.cpp
    src/text/fonts/cff_charset.h
    src/text/fonts/cff_charset.cpp
    src/text/fonts/cff_dictionary_reader.h
    src/text/fonts/cff_dictionary_reader.cpp
    src/text/fonts/cff_font_program.h
    src/text/fonts/cff_font_program.cpp
    src/text/fonts/cff_index.h
    src/text/fonts/cff_index.cpp
    src/text/fonts/cff_strings_data.h
    src/text/fonts/cff_strings_data.cpp
    src/text/fonts/cff_top_dictionary.h
    src/text/fonts/cff_top_dictionary.cpp
    src/text/fonts/character_code.h
    src/text/fonts/character_code.cpp
    src/text/fonts/cid_map.h
    src/text/fonts/cid_map.cpp
    src/text/fonts/cmap.h
    src/text/fonts/cmap.cpp
    src/text/fonts/cmap_parser.h
    src/text/fonts/cmap_parser.cpp
    src/text/fonts/cmap_token.h
    src/text/fonts/cmap_tokenizer.h
    src/text/fonts/cmap_tokenizer.cpp
    src/text/fonts/cmap_tokenizer_base.h
    src/text/fonts/codespace.h
    src/text/fonts/codespace.cpp
    src/text/fonts/composite_font.h
    src/text/fonts/composite_font.cpp
    src/text/fonts/composite_font_metrics.h
    src/text/fonts/composite_font_metrics.cpp
    src/text/fonts/document_font_base.h
    src/text/fonts/document_font_base.cpp
    src/text/fonts/encoding_tables.h
    src/text/fonts/encoding_tables.cpp
    src/text/fonts/encoding_tables_data.h
    src/text/fonts/encoding_tables_data.cpp
    src/text/fonts/font_base.h
    src/text/fonts/font_factory.h
    src/text/fonts/font_factory.cpp
    src/text/fonts/font_metrics.h
    src/text/fonts/font_metrics.cpp
    src/text/fonts/font_metrics_data.h
    src/text/fonts/font_metrics_data.cpp
    src/text/fonts/font_program_base.h
    src/text/fonts/glyph_list.h
    src/text/fonts/glyph_list.cpp
    src/text/fonts/glyph_list_data.h
    src/text/fonts/glyph_list_data.cpp
    src/text/fonts/predefined_cmaps.h
    src/text/fonts/predefined_cmaps.cpp
    src/text/fonts/simple_font.h
    src/text/fonts/simple_font.cpp
    src/text/fonts/simple_font_encoding.h
    src/text/fonts/simple_font_encoding.cpp
    src/text/fonts/type1_font_program.h
    src/text/fonts/type1_font_program.cpp
    src/text/fonts/type3_font.h
    src/text/fonts/type3_font.cpp
    src/text/fonts/unicode_map.h
    src/text/fonts/unicode_map.cpp
    src/text/layout/character_grid.h
    src/text/layout/character_grid.cpp
    src/text/layout/duplicate_glyph_filter.h
    src/text/layout/duplicate_glyph_filter.cpp
    src/text/layout/glyph_transition.h
    src/text/layout/glyph_transition.cpp
    src/text/layout/physical_layout_formatter.h
    src/text/layout/physical_layout_formatter.cpp
    src/text/layout/reading_order_formatter.h
    src/text/layout/reading_order_formatter.cpp
    src/text/layout/segment_builder.h
    src/text/layout/segment_builder.cpp
    src/text/layout/span_builder.h
    src/text/layout/span_builder.cpp
    src/text/layout/text_formatter_base.h
    src/text/layout/text_glyph.h
    src/text/layout/text_glyph.cpp
    src/text/layout/text_line.h
    src/text/layout/text_line.cpp
    src/text/layout/text_row.h
    src/text/layout/text_row.cpp
    src/text/layout/text_segment.h
    src/text/output/json_text_writer.h
    src/text/output/json_text_writer.cpp
    src/text/output/plain_text_writer.h
    src/text/output/plain_text_writer.cpp
    src/text/output/text_writer_base.h
    src/text/output/text_writer_base.cpp
)

if(MSVC)
    target_sources(vanillapdf-cli PRIVATE src/vanillapdf-cli.manifest)
endif()

target_link_libraries(vanillapdf-cli PRIVATE
    vanillapdf::vanillapdf
    CLI11::CLI11
    fmt::fmt
    nlohmann_json::nlohmann_json
)

# GCC 8 (Rocky Linux 8) keeps std::filesystem in a separate library
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9)
    target_link_libraries(vanillapdf-cli PRIVATE stdc++fs)
endif()

target_include_directories(vanillapdf-cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(vanillapdf-cli PRIVATE
    VANILLAPDF_CLI_VERSION="${PROJECT_VERSION}"
)

set_target_properties(vanillapdf-cli PROPERTIES
    OUTPUT_NAME vanillapdf-cli
)

vanillapdf_cli_configure_msvc_runtime(vanillapdf-cli)

# On Windows with a shared vanillapdf build, copy the DLL and its runtime
# dependencies (OpenSSL, zlib, etc.) alongside the executable so tests and
# direct invocation work without adding the vanillapdf output directory to PATH.
# Not needed for static builds (BUILD_SHARED_LIBS=OFF) or system installs.
if(WIN32 AND NOT VANILLAPDF_CLI_EXTERNAL_VANILLAPDF AND BUILD_SHARED_LIBS)
    add_custom_command(TARGET vanillapdf-cli POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<TARGET_FILE_DIR:vanillapdf::vanillapdf>"
            "$<TARGET_FILE_DIR:vanillapdf-cli>"
        COMMENT "Copying vanillapdf runtime dependencies"
    )
endif()

# Install
include(GNUInstallDirs)

# A wheel (pyproject.toml) carries the binary as a script, which pip puts on PATH.
# LICENSE and NOTICE.md go in through license-files, so nothing else is installed.
if(SKBUILD)
    install(TARGETS vanillapdf-cli
        RUNTIME DESTINATION ${SKBUILD_SCRIPTS_DIR}
    )
else()
    install(TARGETS vanillapdf-cli
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(FILES LICENSE NOTICE.md README.md
        DESTINATION ${CMAKE_INSTALL_DOCDIR}
    )
endif()

# Packaging
set(CPACK_PACKAGE_NAME "vanillapdf-cli")
set(CPACK_PACKAGE_VENDOR "Vanilla.PDF Labs")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})

# Emit a <archive>.sha256 next to each package (replaces manual sha256sum).
set(CPACK_PACKAGE_CHECKSUM SHA256)

# DEB
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libvanillapdf (>= 2.4.0), libfmt10")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")

# RPM
set(CPACK_RPM_PACKAGE_REQUIRES "libvanillapdf >= 2.4.0, fmt")
set(CPACK_RPM_PACKAGE_LICENSE "Apache-2.0")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Text")

include(CPack)

# Tests
if(VANILLAPDF_CLI_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
