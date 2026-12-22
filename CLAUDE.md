# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

```bash
cmake --preset default      # configure (system packages)
cmake --preset vcpkg         # configure (vcpkg, needs VCPKG_ROOT)
cmake --preset vcpkg-dev     # configure (vcpkg + vanillapdf from source via FetchContent)
cmake --build build          # build
ctest --test-dir build -C Debug --output-on-failure  # test (Windows)
ctest --test-dir build --output-on-failure            # test (Linux/Mac)
cmake --install build        # install
cpack --config build/CPackConfig.cmake  # package (deb/rpm)
```

Dependencies: `vanillapdf` (libvanillapdf) and `CLI11`, resolved via `find_package()`. For development, use the `vcpkg` preset with `VCPKG_ROOT` set. Use the `vcpkg-dev` preset to build against vanillapdf from source (controlled by `VANILLAPDF_GIT_TAG`).

## Packaging

**Release archives**: `release.yml` builds the same platforms as the vanillapdf NuGet packages (Linux in the private `ghcr.io/vanillapdf/vanillapdf-rockylinux-*:9` images, so glibc 2.34 is the floor). Only the CLI is packaged: vanillapdf is `EXCLUDE_FROM_ALL`, and `scripts/verify_package.sh` fails on anything else in the archive. When a dependency is added to `vcpkg.json`, add its license to `NOTICE.md`.

**Snap**: `release.yml` repackages the tested Linux release binary (`snap/snapcraft.yaml`, `dump` plugin), installs it on an x64 and an arm64 runner, and attaches both snaps to the release with the same provenance and SBOM attestations as the archives. Nothing is uploaded to the Snap Store yet, and CI holds no store credentials; Store publishing is in progress (noted in `docs/installation.md`).

**deb/rpm**: CPack targets, system package dependencies declared in `CMakeLists.txt`.

**Homebrew**: `homebrew/vanillapdf-cli.rb.in` is a template with `@PLACEHOLDER@` variables substituted at release time. The formula depends on `vanillapdf` (the Homebrew formula) and `cli11`; no extra cmake flags are needed since vcpkg is not activated (no toolchain file) and FetchContent is not triggered (`VANILLAPDF_GIT_TAG` defaults to empty).

## Architecture

C++17 CLI tool built on the [vanillapdf](https://github.com/vanillapdf/vanillapdf) C API (`vanillapdf/c_vanillapdf_api.h`) and [CLI11](https://github.com/CLIUtils/CLI11) for argument parsing. Binary output name is `vanillapdf-cli`.

**Command pattern** (same as `vanillapdf.tools` in the library repo): each command lives in `src/commands/<name>.cpp` and exposes `register_<name>(CLI::App& app, int& exit_code)`, declared in `commands/commands.h`. Registration creates a CLI11 subcommand bound to a `<Name>Options` struct; the callback runs `process_<name>(options)` and stores its result in `exit_code`, which `main` returns. Everything except the register function sits in an anonymous namespace. Commands throw on failure; `main` catches `PdfException` / `PageRangeException` once and reports them.

**Shared utilities** (`src/utils/`, all in namespace `vanillapdf::cli`):
- `error.h` — `THROW_IF_NOT_SUCCESS(call, context)` (throws `PdfException`, recording the failed call, file and line), `PdfException`, `last_error_message()`, `report_error()` (prints to stderr; under `-v` adds the library's last error message and the failed call), and the `g_verbose` flag.
- `handle_guard.h` — `HandleGuard<Handle, ReleaseFn>` RAII wrapper for C API handles, copied from `vanillapdf.tools`: pass `guard.out()` to Create/Get functions and the guard itself where a handle is expected (implicit conversion). Aliases: `DocumentGuard`, `CatalogGuard`, `PageTreeGuard`, `FileGuard`, `BufferGuard`, and others.
- `encoding.h` — `to_string_utf8(StringObjectHandle*)` decodes a PDF text string (PDFDocEncoding / UTF-16BE / UTF-8) to UTF-8 via `TextStringEncoding_Detect`.
- `json.h` — `json_escape(string_view)` escapes a string as a JSON string literal (built with fmt).
- `page_range.h` — `resolve_page_range(range, page_count)` parses `-p` / `--pages` into a set of 1-based pages; throws `PageRangeException`.

**Text extraction** (`src/text/`, namespace `vanillapdf::cli::text`, used by `extract-text`): one class per file, `PascalCase` methods and no anonymous namespaces, as in the library.
- `fonts/` decodes shown strings to Unicode and widths. `FontBase` is the interface, `FontFactory` creates the fonts of a document, `CMapParser` / `PredefinedCMaps` and `FontProgramBase` (Type1, CFF) read their encodings.
- `content/` interprets page content. `ContentInterpreter` handles the operators, `TextRenderer` places the glyphs, `PageTextExtractor` is the entry point.
- `layout/` turns glyphs into text (`TextFormatterBase`: reading order or physical layout) and `output/` writes it (`TextWriterBase`: plain or JSON).
- The modules listed in `TEXT_PARSER_SOURCES` (`tests/CMakeLists.txt`) must stay free of the C API, as the unit and fuzz tests build them without vanillapdf.
- `utils/object_utils.h` is the exception to the error handling above: it returns empty guards instead of throwing, since broken fonts are common. `DictionaryObject_Find` and `ArrayObject_GetValue` do not resolve indirect references, but these helpers do.
- A small document can ask for unlimited work (forms that draw each other, characters that stand for long texts). Anything it can repeat needs a `MAXIMUM_*` limit in the class that does the work, far above real documents. Text that is left out is reported with `PageText::AddProblem`.
- Numbers from a document can have any value: use `MathUtils::SafeAdd` / `SafeMultiply` / `SafeTruncate` where a result may not fit, and `NumberUtils` to parse text. They return no value instead of throwing.
- `glyph_list_data.cpp`, `encoding_tables_data.cpp` and `font_metrics_data.cpp` are generated by `scripts/generate_text_tables.py`. The PDF fixtures are written by `scripts/make_text_fixtures.py`.

**Fuzz tests** (`tests/fuzz/`): libFuzzer targets for the font parsers, the layout and whole documents, built with `VANILLAPDF_CLI_ENABLE_FUZZING=ON` (Clang or Visual Studio). Seeds are in `tests/fuzz/corpus/`. `fuzz_page_content` and `fuzz_document` (Clang only) go through the library as well, the latter seeded with `tests/fixtures/text`; add the sanitizers to `CMAKE_CXX_FLAGS` to check the library too.

Dependencies (`vanillapdf`, `CLI11`, `fmt`) come via `find_package`; `fmt` is used directly by the CLI. GoogleTest backs the unit tests and is only pulled in when `VANILLAPDF_CLI_ENABLE_TESTS=ON` (off by default; on in the dev/CI presets).

## Conventions

The code follows the vanillapdf coding style; see `.claude/rules/coding-style.md`. In short:

- C++17, no extensions (`CMAKE_CXX_EXTENSIONS OFF`)
- `.h` / `.cpp` files; declarations in the header, definitions in the source file (templates excepted)
- `#ifndef` include guards named `_VANILLAPDF_CLI_<FILE>_H`, closed with `#endif /* _VANILLAPDF_CLI_<FILE>_H */`, not `#pragma once`
- Packaging target: deb/rpm via CPack, dependencies come from system packages (not vendored)

## Branching

- Create branches with a `fix/` or `feature/` prefix (e.g., `fix/split-offset`, `feature/metadata-write`).
- `release/*` branches (e.g., `release/1.0`, `release/2.0`) are **restricted for maintenance**. Do not create or push to them; they are reserved for release maintainers.
