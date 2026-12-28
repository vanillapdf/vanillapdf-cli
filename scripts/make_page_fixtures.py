#!/usr/bin/env python3
"""Write the PDF files used by the tests that combine documents.

Usage: make_page_fixtures.py [<output directory>]

Requires pikepdf (pip install pikepdf). The output directory defaults to
tests/fixtures. The files are committed, so this only has to be run to change
or add one.
"""

import sys
from pathlib import Path

import pikepdf
from pikepdf import Dictionary, Name


def write_pages(path, texts):
    """Write one page for each text, which tells the pages of a document apart."""
    with pikepdf.new() as document:
        font = document.make_indirect(Dictionary(
            Type=Name.Font, Subtype=Name.Type1, BaseFont=Name.Helvetica, Encoding=Name.WinAnsiEncoding))

        for text in texts:
            page = document.add_blank_page(page_size=(300, 200))
            page.Resources = Dictionary(Font=Dictionary(F1=font))
            page.Contents = document.make_stream(f"BT /F1 12 Tf 20 150 Td ({text}) Tj ET".encode("ascii"))

        # Running the script again must not change the files
        document.save(path, deterministic_id=True)

    print(f"wrote {path}")


def main():
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent.parent / "tests" / "fixtures"
    output.mkdir(parents=True, exist_ok=True)

    write_pages(output / "numbers.pdf", ["one", "two", "three"])
    write_pages(output / "letters.pdf", ["A", "B"])


if __name__ == "__main__":
    main()
