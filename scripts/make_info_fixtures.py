#!/usr/bin/env python3
"""Write the PDF files used by the info and metadata tests.

Usage: make_info_fixtures.py [<output directory>]

The output directory defaults to tests/fixtures. The files are committed, so this only
has to be run to change or add one. Needs pikepdf (pip install pikepdf).
"""

import sys
from pathlib import Path

import pikepdf

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"


def write_document(path, title):
    """Write a document with one empty page and the bytes of the title."""
    with pikepdf.new() as pdf:
        pdf.add_blank_page()
        pdf.trailer.Info = pdf.make_indirect(pikepdf.Dictionary(Title=pikepdf.String(title)))
        pdf.save(path, static_id=True)


def write_info_stream(path):
    """Write a damaged document, whose information dictionary is a stream."""
    with pikepdf.new() as pdf:
        pdf.add_blank_page()
        pdf.trailer.Info = pdf.make_stream(b"Not an information dictionary")
        pdf.save(path, static_id=True)


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)

    output = Path(sys.argv[1]) if len(sys.argv) == 2 else FIXTURES

    # Starts like UTF-8, but contains an invalid byte
    write_document(output / "invalid_title.pdf", b"\xef\xbb\xbfA\xffB")
    write_document(output / "empty_title.pdf", b"")
    write_info_stream(output / "info_stream.pdf")


if __name__ == "__main__":
    main()
