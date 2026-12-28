# Coding Style

The model is the C++ code of the [vanillapdf](https://github.com/vanillapdf/vanillapdf) library
(`src/vanillapdf`, and its own `.claude/rules/coding-style.md`), not its tools. In this repository, `src/text` and
the classes in `src/utils` show it best.

**Older code differs.** Most commands and some helpers use `snake_case` functions in anonymous namespaces. New
code follows this document, also in those files. Do not convert the code around it as a side effect of another
change: that is a pull request of its own, without changes in behaviour.

## Structure

- Small classes with one responsibility, each in its own `.h` and `.cpp` file, named after the class in
  `snake_case` (`DuplicateGlyphFilter` in `duplicate_glyph_filter.h`).
- Declarations in the header, definitions in the source file. Exceptions are templates, `constexpr` and
  trivial getters of plain structs.
- **No anonymous namespaces**, and no `static` functions outside of a class. A helper is a private method, or a
  class of its own when it can be tested or used separately. Unit tests may have small `static` helpers.
- Helpers without state are static methods of a class named `<Topic>Utils` (`MathUtils::SafeAdd`), not free
  functions. The `register_<name>` functions of the commands are the exception.
- Separate reading, deciding and printing. Logic that does not need the C API goes into a class that does not
  include it, so that it can be unit tested.
- Take dependencies through an interface (`TextFormatterBase`) where a test needs to replace them.

## Functions

- One thing per function, short enough to read without scrolling. Split a loop with a long body into methods.
- Dense code is hard to review. Prefer a few named steps over one clever expression.
- Return early instead of nesting.
- Do not pass the result of a call directly into another call. Store it in a named variable first.
  `THROW_IF_NOT_SUCCESS(call, ...)` around one library call is fine.
  - Good:
    ```cpp
    auto escaped_name = UnicodeUtils::EscapeControlCharacters(name);
    output.append(escaped_name);
    ```
  - Avoid: `output.append(UnicodeUtils::EscapeControlCharacters(name));`

## Naming

| What | Style | Example |
|---|---|---|
| Classes, structs, enums | `PascalCase` | `TextRenderer` |
| Methods | `PascalCase` | `ReadCIDCharacters` |
| Parameters, locals, struct fields | `snake_case` | `page_count` |
| Class data members | `m_` prefix | `m_page_tree` |
| Constants | `UPPER_CASE` | `MAXIMUM_FORM_DEPTH` |
| Template parameters | `PascalCase` | `ReleaseFn` |

- Full words, not abbreviations: `options`, `dictionary`, `signature`, `iterator`. Only loop indexes (`i`) and
  caught exceptions (`ex`) are short.
- Accessors start with `Get`, questions with `Is`, `Has` or `Can`. Lookups that may find nothing start with
  `Find` and return `std::optional` or an empty guard.
- Base classes end in `Base` (`FontBase`), exceptions in `Exception`.
- Acronyms keep their case: `CMapParser`, `JSONTextWriter`, `ReadUTF16CodePoint`.
- The converted form of a variable ends in `_converted` (`page_number_converted`).

## Files

- Include guards named after the file, not `#pragma once`:
  ```cpp
  #ifndef _VANILLAPDF_CLI_PAGE_RANGE_H
  #define _VANILLAPDF_CLI_PAGE_RANGE_H
  ...
  #endif /* _VANILLAPDF_CLI_PAGE_RANGE_H */
  ```
- Includes in three groups with a blank line between them, each sorted: project headers (in a source file, its
  own header first), third-party headers, the standard library.
- One namespace per line, closed with a short comment (`} // cli`).

## Comments

- Say why, or what is not obvious from the code: a rule of the PDF format, the reason for a limit, a trap in the
  library. Do not repeat the code.
- Plain, short sentences.
- `/** @brief ... */` for classes and public methods whose name does not say everything, `//` for the rest.
- A limit has a comment that explains its value.
- Refer to an issue with its full URL on a line of its own: `// See also: https://github.com/...`

## Variables and Types

- `= value` for initialization, parentheses for constructors, no braces: `int count = 0;`,
  `CLI::App app("...")`.
- One declaration per line.
- Return an empty value explicitly: `return std::string();`, not `return {};`. Use `std::nullopt` for no value.
- `std::move` only where it is needed, such as for a `HandleGuard` or a `std::unique_ptr`.
- Constants of a class are `static constexpr` members. Large tables go to a `*_data.cpp` file.
- Enums are `enum class`, and the first entry is always `Undefined = 0`. Every `switch` over an enum has a
  `default:` case.

## Control Flow

- Braces around every body, even a single `return`.
- A blank line after a closing brace, unless another one follows.
- `count += 1;` instead of `count++;` as a statement. `i++` in a `for` header is fine.
- Combine conditions with the same result with `||`.
- In bounds checks the size is on the left: `if (data.size() <= position)`.
- Do not put different code into a group of similar lines without a blank line and a comment.

## Data from Documents

Everything in a document can be wrong, missing, huge or made to do harm. No document may crash the tool, make it
run forever or use up the memory.

- Use `MathUtils::SafeAdd`, `SafeMultiply` and `SafeTruncate` where a result may not fit. They return no value
  instead of overflowing.
- Parse numbers with `NumberUtils` or `std::from_chars`, never `strtol`, `atoi` or `std::stoi`.
- Check sizes and offsets before allocating or reading.
- Limit loops and recursion that a document controls.
- Floating point values can be infinite or not a number. Check them before converting or printing.
- Do not print text from a document to the terminal unchecked, as it can contain control characters.

## Error Handling

- Put every library call into `THROW_IF_NOT_SUCCESS(call, "Failed to ...")`. The text is what the user sees.
- When a result other than success is expected, store it in a variable, test it, and pass the variable to the
  macro for the remaining errors.
- Throw `PdfException(code, message)` for errors of the command itself.
- Messages are short and say what is wrong, without a period: `The output file is the input file`.

## Example

```cpp
struct SplitOptions {
    std::string input;
    std::string output;
};

class SplitCommand {
public:
    explicit SplitCommand(const SplitOptions& options);

    int Run();

private:
    void OpenDocument();
    size_type GetPageCount() const;

    SplitOptions m_options;
    DocumentGuard m_document;
    PageTreeGuard m_page_tree;
};

SplitCommand::SplitCommand(const SplitOptions& options) : m_options(options) {
}

int SplitCommand::Run() {
    OpenDocument();
    auto page_count = GetPageCount();
    std::cerr << "Pages: " << page_count << "\n";
    return VANILLAPDF_CLI_ERROR_SUCCESS;
}

void SplitCommand::OpenDocument() {
    THROW_IF_NOT_SUCCESS(Document_Open(m_options.input.c_str(), m_document.out()), "Failed to open document");

    CatalogGuard catalog;
    THROW_IF_NOT_SUCCESS(Document_GetCatalog(m_document, catalog.out()), "Failed to get catalog");
    THROW_IF_NOT_SUCCESS(Catalog_GetPages(catalog, m_page_tree.out()), "Failed to get page tree");
}

size_type SplitCommand::GetPageCount() const {
    size_type page_count = 0;
    THROW_IF_NOT_SUCCESS(PageTree_GetPageCount(m_page_tree, &page_count), "Failed to get page count");
    return page_count;
}

void register_split(CLI::App& app, int& exit_code) {
    auto options = std::make_shared<SplitOptions>();
    auto* command = app.add_subcommand("split", "Split pages from a PDF document");

    command->add_option("input", options->input, "Input PDF file")
        ->required()
        ->check(CLI::ExistingFile);
    command->add_option("-o,--output", options->output, "Output PDF file")
        ->required();

    command->callback([options, &exit_code]() {
        SplitCommand split(*options);
        exit_code = split.Run();
    });
}
```
