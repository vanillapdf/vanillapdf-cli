# Testing

Every fix gets a test that fails without it. Try it on the old code: a test that passes there proves nothing.

## Which Kind

| Kind | Where | Use it for |
|---|---|---|
| Unit test | `tests/unit/<file>_test.cpp` | Logic without the C API, corner cases, numbers at their limits |
| Command test | `tests/cmake/<command>.cmake` | Options, output, exit codes, files that are written |
| Fuzz test | `tests/fuzz/fuzz_<topic>.cpp` | Parsers and everything else that reads bytes from a document |

If something is hard to unit test, the class probably does too much.

## Unit Tests

- GoogleTest. List a new file, and the sources it tests, in `tests/CMakeLists.txt`.
- The test program does not link vanillapdf. Code that needs the C API is covered by command tests.
- Replace dependencies with a fake that implements the interface (`FakeFormatter` in `text_writer_test.cpp`).
- For numbers, test zero, negative values, the limits of the type, infinity and NaN.

## Command Tests

- One `add_test` per check, named `cli_<command>_<what>`. Outputs go to `${CMAKE_BINARY_DIR}`.
- Tests that need the output of another one use `FIXTURES_SETUP` and `FIXTURES_REQUIRED`, not the order.
- CTest ignores the exit code when a test has a `PASS_REGULAR_EXPRESSION`. Check the two in separate tests.
- `WILL_FAIL` also passes when the command fails for another reason. Check the message as well.
- Keep logic out of CMake scripts. Copying, running and comparing is fine there; editing a PDF is not.

## Fixtures

- Small files made for one test are in `tests/fixtures/` and committed. A Python script in `scripts/` writes
  them (`make_text_fixtures.py`), so that it is clear what is in them and they can be changed. The tests do not
  run Python, as CI has no guarantee for it.
- Running a script again must not change the other files, unless they contain something like a time.
- Real documents belong in [vanillapdf-testdata](https://github.com/vanillapdf/vanillapdf-testdata), which
  records their source and license. So do files that the library and its bindings should test too.
- Fixtures are public. Do not use private documents, not even as parts.

## Fuzzing

`VANILLAPDF_CLI_ENABLE_FUZZING=ON` builds the targets with libFuzzer (Clang or Visual Studio). Seeds are in
`tests/fuzz/corpus/`. `fuzz_page_content` and `fuzz_document` go through the library, and need Clang.

```bash
fuzz_cmap -max_total_time=60 <new inputs> tests/fuzz/corpus/cmap
```

- Run the affected target after changing a parser, the layout or the content interpreter.
- Turn a crash into a unit test with the smallest input that shows it.
- To check the library as well, add the sanitizers to `CMAKE_CXX_FLAGS`.

## Before a Pull Request

- Run all tests, in Release. That takes seconds, only building takes long.
- For changes to `extract-text`, compare the output for the testdata corpus before and after, and explain every
  difference.
- GCC and Clang find problems that Visual Studio does not. CI builds on Linux too, but trying it first is faster.
