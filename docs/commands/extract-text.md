# extract-text

Extract the text of a PDF, as plain text or as JSON with positions.

## Synopsis

```
vanillapdf-cli extract-text <input> [-o <output>] [-p <range>] [--layout] [--json] [--password <password>]
```

## Arguments

| Argument | Required | Description |
|---|---|---|
| `input` | Yes | Source PDF file |
| `-o`, `--output` | No | Output file. Omit to write to standard output. |
| `-p`, `--pages` | No | Pages to extract, as a [page range](index.md#page-ranges), e.g. `1-3,7,last`. Omit for all pages. |
| `--layout` | No | Arrange the text as on the page, keeping columns aligned |
| `--json` | No | Emit the text and its positions as JSON |
| `--password` | No | Password for an encrypted input |

`-p` selects pages here, so the password has no short option.

## Examples

```sh
# Print the text of a document
vanillapdf-cli extract-text report.pdf

# Save the first three pages to a file
vanillapdf-cli extract-text report.pdf -o report.txt -p 1-3

# Keep the columns of a table aligned
vanillapdf-cli extract-text invoice.pdf --layout
```

## Output

The text is UTF-8, with a form feed character between pages.

By default, text comes in the order it was drawn, which is the reading order in
most documents. A page drawn in another order, such as a table filled in column
by column, is easier to read with `--layout`. It sorts the text by position and
pads it with spaces.

The output includes invisible text, such as the text layer of a scanned
document. It leaves out text outside the visible area of the page, and letters
drawn twice to look bold.

## JSON output

```sh
vanillapdf-cli extract-text report.pdf -p 1 --json
```

```json
{
  "pages": [
    {
      "page": 1,
      "width": 612.0,
      "height": 792.0,
      "rotation": 0,
      "text": "Annual Report\n",
      "spans": [
        {"text": "Annual Report", "x": 72.0, "y": 62.4, "width": 75.36, "height": 12.0, "font": "Helvetica", "size": 12.0}
      ]
    }
  ]
}
```

The command writes each page on a single line. The example has more line breaks to
make it easier to read, and a tool such as `jq` can add them.

A span is a run of text on one line in one font. `x` and `y` are the top left
corner of its box, in points from the top left corner of the page as displayed,
with the page rotation applied. The height of the box is based on the font size,
not on the shapes of the letters.

## Errors

A page that cannot be read does not stop the command. It is reported on
`stderr`, the remaining pages are extracted, and the exit code is 1. In JSON
output such a page has `null` for its text and size.

## Limitations

Some PDF files do not say which characters their glyphs stand for. Such glyphs
are written as `�` (U+FFFD), and `-v` lists how many there are in each font. This
affects:

- composite fonts (`Identity-H`) without a `/ToUnicode` map,
- Chinese, Japanese and Korean fonts that use a legacy encoding, such as
  Shift-JIS or Big5, without a `/ToUnicode` map,
- fonts with meaningless glyph names, such as some bitmap fonts made by TeX.

Text in annotations and form fields is not extracted, and neither is text that
is part of an image. Right-to-left text stays in the order it was drawn.
