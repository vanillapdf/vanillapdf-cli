#!/usr/bin/env python3
"""Write the PDF file used by the info tests.

Usage: make_info_fixtures.py [<output directory>]

The output directory defaults to tests/fixtures. The file is committed, so this only
has to be run to change it. Needs pikepdf (pip install pikepdf).
"""

import sys
from pathlib import Path

import pikepdf

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"


def write_invalid_title(path):
    """Write a document with a title that starts like UTF-8, but contains an invalid byte."""
    with pikepdf.new() as pdf:
        pdf.add_blank_page()
        pdf.trailer.Info = pdf.make_indirect(pikepdf.Dictionary(Title=pikepdf.String(b"\xef\xbb\xbfA\xffB")))
        pdf.save(path, static_id=True)


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)

    output = Path(sys.argv[1]) if len(sys.argv) == 2 else FIXTURES
    write_invalid_title(output / "invalid_title.pdf")


if __name__ == "__main__":
    main()
