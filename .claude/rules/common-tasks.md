# Common Tasks

## Adding a Command

1. Write `src/commands/<name>.cpp` with a class for the command, see the example in `coding-style.md`. Move logic
   that does not need the C API to a class in `src/utils/` or a folder of its own.
2. Declare `register_<name>` in `commands/commands.h` and call it in `main.cpp`.
3. Add the file to `CMakeLists.txt`.
4. Add `tests/cmake/<name>.cmake` with tests for the help, missing arguments, the result and errors, and include
   it in `tests/CMakeLists.txt`.
5. Write `docs/commands/<name>.md`. Add it to the table in `docs/commands/index.md`, to `docs/index.md` and to
   `README.md`.

## Adding an Option

- Use the same name as in other commands: `-o,--output`, `-p,--pages`, `--password`, `--json`.
- Create `--json` output as `nlohmann::ordered_json` and write it with `JSONUtils`, never as text.
- `--json` output has the same keys every time. A missing value is `null`, and the output is valid JSON for any
  document.
- Do not change the meaning of an existing option, exit code or JSON key without saying so in the pull
  request, as the release notes are written from it.
- Add it to the table in `docs/commands/<name>.md`.

## Updating vanillapdf

1. Change `VANILLAPDF_GIT_TAG` in `cmake/vanillapdf.cmake`.
2. If the CLI needs functions of the new version, raise the version of `libvanillapdf` in the deb and rpm
   sections of `CMakeLists.txt`.
3. Run all tests, and the comparison for `extract-text` in `testing.md`.
4. Look for workarounds that are not needed any more, and for issues labelled `needs-native-api`.

## Updating vcpkg

`update-vcpkg.yml` does it every week and opens a pull request. It can be started by hand, and is a dry run
then unless that is turned off.

## Previewing the Documentation

```bash
pip install -r docs/requirements.txt
sphinx-build -W -b html docs docs/_build/html
```
