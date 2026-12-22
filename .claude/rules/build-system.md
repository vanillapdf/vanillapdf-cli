# Build System

## Presets

| Preset | Dependencies |
|---|---|
| none, `ci` | vcpkg is downloaded, vanillapdf is built at the pinned tag |
| `ci-windows-static`, `ci-windows-arm64-static` | The same with static libraries and runtime, as in releases |
| `vcpkg` | An existing vcpkg (`VCPKG_ROOT`) |
| `vcpkg-static`, `vcpkg-static-md` | The same, static, on Windows |
| `vcpkg-dev` | vanillapdf from its `main` branch |
| `default` | Everything from the system, for deb, rpm and Homebrew |

- All build into `build/`. Use `-B` for another directory, such as `build-static/`.
- Use a static build on Windows. With shared libraries OpenSSL does not find its legacy provider, and
  encryption and signing fail with code 10.
- Tests are off by default. The presets turn them on, except for `default`.

## Where to List Files

There is no `GLOB`. A new file has to be added to:

| File | List |
|---|---|
| Source or header | `add_executable` in `CMakeLists.txt` |
| Unit test and the source it tests | `tests/CMakeLists.txt` |
| Parser without the C API | also `TEXT_PARSER_SOURCES` in `tests/CMakeLists.txt` |
| Command tests | an `include` in `tests/CMakeLists.txt` |
| Fuzz target | `tests/fuzz/CMakeLists.txt` |
| Documentation page | `docs/index.md` |

## Dependencies

- vanillapdf, CLI11 and fmt. The tests also use GoogleTest and nlohmann-json.
- The versions are pinned in one place each: vanillapdf by `VANILLAPDF_GIT_TAG` in `cmake/vanillapdf.cmake`,
  vcpkg and all of its packages by `GIT_TAG` in `cmake/vcpkg_init.cmake`.
- Every dependency must also be available from the system (`VANILLAPDF_CLI_EXTERNAL_*`), as deb, rpm and Homebrew
  do not use vcpkg.
- Avoid new dependencies. The standard library and fmt cover most needs.

## Requirements

- C++17 without extensions, CMake 3.20.
- Compilers: Visual Studio 2019, GCC 10, Clang 12 or newer. They do not all have the same library support, so
  check a less common function before using it.
