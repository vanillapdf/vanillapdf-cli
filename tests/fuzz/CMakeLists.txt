# Fuzz tests of the parsers for data in fonts, which a document can fill with anything.
# They need libFuzzer, which comes with Clang and with Visual Studio.
#
#   cmake --build <build directory> --target fuzz_cmap
#   mkdir corpus && fuzz_cmap -max_total_time=60 corpus tests/fuzz/corpus/cmap
#
# New inputs are written to the first directory.

if(MSVC)
    set(FUZZ_COMPILE_OPTIONS /fsanitize=fuzzer /fsanitize=address /Zi)
    set(FUZZ_LINK_OPTIONS /INCREMENTAL:NO /DEBUG)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(FUZZ_COMPILE_OPTIONS -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined
        -fno-omit-frame-pointer)
    set(FUZZ_LINK_OPTIONS -fsanitize=fuzzer,address,undefined)
else()
    message(FATAL_ERROR "Fuzz tests require Clang or Visual Studio (found ${CMAKE_CXX_COMPILER_ID})")
endif()

# The instrumented parsers, shared by all targets. The writers are left out, as these
# targets do not use them.
set(FUZZ_SOURCES ${TEXT_PARSER_SOURCES})
list(FILTER FUZZ_SOURCES EXCLUDE REGEX "/output/|/json")
add_library(fuzz_parsers STATIC ${FUZZ_SOURCES})
target_include_directories(fuzz_parsers PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_compile_options(fuzz_parsers PUBLIC ${FUZZ_COMPILE_OPTIONS})
vanillapdf_cli_configure_msvc_runtime(fuzz_parsers)

function(add_fuzz_target name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE fuzz_parsers)
    target_link_options(${name} PRIVATE ${FUZZ_LINK_OPTIONS})
    vanillapdf_cli_configure_msvc_runtime(${name})
endfunction()

add_fuzz_target(fuzz_cmap)
add_fuzz_target(fuzz_type1_font)
add_fuzz_target(fuzz_cff_font)
add_fuzz_target(fuzz_unicode)
add_fuzz_target(fuzz_layout)

# Page content and whole documents, which need the library. It only reports memory errors
# when it is built with the sanitizers too, by adding them to CMAKE_CXX_FLAGS. Visual
# Studio cannot mix code built with and without them.
#
#   fuzz_page_content -max_total_time=60 corpus tests/fuzz/corpus/page_content
#   fuzz_document -max_total_time=60 -timeout=60 corpus tests/fixtures/text
if(NOT MSVC)
    # Everything the CLI has except for the commands
    get_target_property(DOCUMENT_SOURCES vanillapdf-cli SOURCES)
    list(FILTER DOCUMENT_SOURCES INCLUDE REGEX "^src/(text|utils)/.*cpp$")
    list(TRANSFORM DOCUMENT_SOURCES PREPEND "${CMAKE_SOURCE_DIR}/")

    add_library(fuzz_extraction STATIC ${DOCUMENT_SOURCES})
    target_include_directories(fuzz_extraction PUBLIC ${CMAKE_SOURCE_DIR}/src)
    target_compile_options(fuzz_extraction PUBLIC ${FUZZ_COMPILE_OPTIONS})
    target_link_libraries(fuzz_extraction PUBLIC vanillapdf::vanillapdf fmt::fmt
        nlohmann_json::nlohmann_json)

    foreach(name fuzz_page_content fuzz_document)
        add_executable(${name} ${name}.cpp)
        target_link_libraries(${name} PRIVATE fuzz_extraction)
        target_link_options(${name} PRIVATE ${FUZZ_LINK_OPTIONS})
    endforeach()
endif()
